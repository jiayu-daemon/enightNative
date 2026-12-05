#include <math.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

typedef struct {
    int input_size;
    int output_size;
    float *weights;
    float *biases;
} Layer;

typedef struct {
    int layer_count;
    int *layer_sizes;
    Layer *layers;
    float **activations;
    float **deltas;
} Network;

static uint32_t random_state = 0x12345678U;

static float random_uniform(void) {
    random_state ^= random_state << 13;
    random_state ^= random_state >> 17;
    random_state ^= random_state << 5;
    return ((float)random_state / (float)UINT32_MAX) * 2.0f - 1.0f;
}

static float sigmoid(float value) {
    return 1.0f / (1.0f + expf(-value));
}

static void free_network(Network *network) {
    int i;
    if (network == NULL) {
        return;
    }
    for (i = 0; i < network->layer_count; ++i) {
        free(network->layers[i].weights);
        free(network->layers[i].biases);
        free(network->activations[i]);
        free(network->deltas[i]);
    }
    free(network->activations[network->layer_count]);
    free(network->deltas[network->layer_count]);
    free(network->activations);
    free(network->deltas);
    free(network->layers);
    free(network->layer_sizes);
}

static int create_network(Network *network, const int *sizes, int layer_count) {
    int i;

    network->layer_count = layer_count - 1;
    network->layer_sizes = (int *)malloc((size_t)layer_count * sizeof(int));
    network->layers = (Layer *)calloc((size_t)network->layer_count, sizeof(Layer));
    network->activations = (float **)calloc((size_t)layer_count, sizeof(float *));
    network->deltas = (float **)calloc((size_t)layer_count, sizeof(float *));

    if (network->layer_sizes == NULL || network->layers == NULL ||
        network->activations == NULL || network->deltas == NULL) {
        return 0;
    }

    for (i = 0; i < layer_count; ++i) {
        network->layer_sizes[i] = sizes[i];
        network->activations[i] = (float *)calloc((size_t)sizes[i], sizeof(float));
        network->deltas[i] = (float *)calloc((size_t)sizes[i], sizeof(float));
        if (network->activations[i] == NULL || network->deltas[i] == NULL) {
            return 0;
        }
    }

    for (i = 0; i < network->layer_count; ++i) {
        Layer *layer = &network->layers[i];
        int weight_count;
        int j;

        layer->input_size = sizes[i];
        layer->output_size = sizes[i + 1];
        weight_count = layer->input_size * layer->output_size;
        layer->weights = (float *)malloc((size_t)weight_count * sizeof(float));
        layer->biases = (float *)malloc((size_t)layer->output_size * sizeof(float));
        if (layer->weights == NULL || layer->biases == NULL) {
            return 0;
        }

        for (j = 0; j < weight_count; ++j) {
            layer->weights[j] = random_uniform();
        }
        for (j = 0; j < layer->output_size; ++j) {
            layer->biases[j] = 0.0f;
        }
    }
    return 1;
}

static void forward(Network *network, const float *input) {
    int i;
    int j;
    int k;

    for (i = 0; i < network->layer_sizes[0]; ++i) {
        network->activations[0][i] = input[i];
    }

    for (i = 0; i < network->layer_count; ++i) {
        Layer *layer = &network->layers[i];
        for (j = 0; j < layer->output_size; ++j) {
            float sum = layer->biases[j];
            for (k = 0; k < layer->input_size; ++k) {
                sum += layer->weights[j * layer->input_size + k]
                    * network->activations[i][k];
            }
            network->activations[i + 1][j] = sigmoid(sum);
        }
    }
}

static void backward_and_update(Network *network, const float *target, float learning_rate) {
    int i;
    int j;
    int k;
    int output_layer = network->layer_count - 1;

    for (j = 0; j < network->layers[output_layer].output_size; ++j) {
        float output = network->activations[output_layer + 1][j];
        network->deltas[output_layer + 1][j] =
            (output - target[j]) * output * (1.0f - output);
    }

    for (i = output_layer - 1; i >= 0; --i) {
        Layer *next = &network->layers[i + 1];
        for (j = 0; j < network->layers[i].output_size; ++j) {
            float error = 0.0f;
            for (k = 0; k < next->output_size; ++k) {
                error += next->weights[k * next->input_size + j]
                    * network->deltas[i + 2][k];
            }
            {
                float output = network->activations[i + 1][j];
                network->deltas[i + 1][j] = error * output * (1.0f - output);
            }
        }
    }

    for (i = 0; i < network->layer_count; ++i) {
        Layer *layer = &network->layers[i];
        for (j = 0; j < layer->output_size; ++j) {
            float delta = network->deltas[i + 1][j];
            layer->biases[j] -= learning_rate * delta;
            for (k = 0; k < layer->input_size; ++k) {
                int weight_index = j * layer->input_size + k;
                layer->weights[weight_index] -= learning_rate * delta
                    * network->activations[i][k];
            }
        }
    }
}

static float mean_squared_error(Network *network,
                                const float inputs[][2],
                                const float targets[][1],
                                int sample_count) {
    float total = 0.0f;
    int i;
    int j;

    for (i = 0; i < sample_count; ++i) {
        forward(network, inputs[i]);
        for (j = 0; j < 1; ++j) {
            float error = network->activations[network->layer_count][j] - targets[i][j];
            total += error * error;
        }
    }
    return total / (float)sample_count;
}

int main(void) {
    const int sizes[] = {2, 4, 1};
    const float inputs[][2] = {
        {0.0f, 0.0f},
        {0.0f, 1.0f},
        {1.0f, 0.0f},
        {1.0f, 1.0f}
    };
    const float targets[][1] = {
        {0.0f},
        {1.0f},
        {1.0f},
        {0.0f}
    };
    Network network = {0};
    int epoch;

    if (!create_network(&network, sizes, 3)) {
        fprintf(stderr, "内存分配失败\n");
        return 1;
    }

    for (epoch = 1; epoch <= 50000; ++epoch) {
        int sample;
        for (sample = 0; sample < 4; ++sample) {
            forward(&network, inputs[sample]);
            backward_and_update(&network, targets[sample], 0.8f);
        }
        if (epoch == 1 || epoch % 5000 == 0) {
            printf("第 %5d 轮，均方误差：%.6f\n",
                   epoch, mean_squared_error(&network, inputs, targets, 4));
        }
    }

    puts("\nXOR 测试结果：");
    {
        int i;
        for (i = 0; i < 4; ++i) {
            float result;
            forward(&network, inputs[i]);
            result = network.activations[network.layer_count][0];
            printf("%.0f XOR %.0f -> %.6f (%.0f)\n",
                   inputs[i][0], inputs[i][1], result,
                   result >= 0.5f ? 1.0f : 0.0f);
        }
    }

    free_network(&network);
    return 0;
}
