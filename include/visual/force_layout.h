//
// Created by basilisk on 08/04/2026.
//

#ifndef PROJECT_GRAPH_FORCE_LAYOUT_H
#define PROJECT_GRAPH_FORCE_LAYOUT_H

#include <cuda_runtime.h>
#include <curand_kernel.h>

#include "Graph.h"

#ifndef BLOCK_SIZE
#define BLOCK_SIZE 256
#endif

struct DeviceGraph {
    int num_vertices;
    int num_edges;

    int* offsets;
    int* edges;

    float *posX, *posY, *posZ;
    float *velX, *velY, *velZ;
    float *forceX, *forceY, *forceZ;

    curandState* randStates;
};

DeviceGraph setupDeviceGraph(const Graph& hostGraph);
void step(DeviceGraph& dg, float k = 40.0f, float dt = 0.01f, float damping = 0.85f, float gravity = 0.4f, float maxSpeed = 150.0f);
void freeDeviceGraph(DeviceGraph& dg);

extern "C" void launchRepackKernel(const DeviceGraph& dg, float* d_vboPtr);

#endif //PROJECT_GRAPH_FORCE_LAYOUT_H
