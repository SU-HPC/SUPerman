/*
 * This file is part of the SUperman repository: https://github.com/SU-HPC/SUPerman
 * Author: Deniz Elbek
 *
 * Please see the papers:
 * 
 * @article{Elbek2026SUperman,
 *   title   = {SUperman: Efficient permanent computation on GPUs},
 *   author  = {Elbek, Deniz and Ta{\c{s}}yaran, Fatih and U{\c{c}}ar, Bora and Kaya, Kamer},
 *   journal = {Computer Physics Communications},
 *   volume  = {321},
 *   pages   = {110027},
 *   year    = {2026},
 *   doi     = {10.1016/j.cpc.2026.110027}
 * }
 *
 * @article{Elbek2027CodeGeneration,
 *   title   = {Fully-Automated Code Generation for Efficient Computation of Sparse Matrix Permanents on GPUs},
 *   author  = {Elbek, Deniz and Kaya, Kamer},
 *   journal = {IEEE Transactions on Parallel and Distributed Systems},
 *   volume  = {38},
 *   number  = {2},
 *   pages   = {193--206},
 *   year    = {2027},
 *   doi     = {10.1109/TPDS.2026.3757889}
 * }
 */

#ifndef SUPERMAN_ALLALGORITHMS_H
#define SUPERMAN_ALLALGORITHMS_H


// CPU
#include "spNaivePerman.h"
#include "dpNaivePerman.h"
#ifdef GMP_AVAILABLE
#include "spArbitraryPerman.h"
#include "dpArbitraryPerman.h"
#endif
#include "DecomposePerman.h"

template <typename C, typename S>
Result cpuSPNaivePerman(Matrix<S>* matrix, Settings* settings)
{
    #ifdef GMP_AVAILABLE
    if (settings->calculationPrecision == ARBITRARY)
    {
        auto permanent = new DecomposePerman<C, S, spArbitraryPerman<C, S> >(matrix, *settings);
        Result result = permanent->computePermanentRecursively();
        delete permanent;
        return result;
    }
    else
    #endif
    {
        auto permanent = new DecomposePerman<C, S, spNaivePerman<C, S> >(matrix, *settings);
        Result result = permanent->computePermanentRecursively();
        delete permanent;
        return result;
    }
}

template <typename C, typename S>
Result cpuDPNaivePerman(Matrix<S>* matrix, Settings* settings)
{
    #ifdef GMP_AVAILABLE
    if (settings->calculationPrecision == ARBITRARY)
    {
        auto permanent = new DecomposePerman<C, S, dpArbitraryPerman<C, S> >(matrix, *settings);
        Result result = permanent->computePermanentRecursively();
        delete permanent;
        return result;
    }
    else
    #endif
    {
        auto permanent = new DecomposePerman<C, S, dpNaivePerman<C, S> >(matrix, *settings);
        Result result = permanent->computePermanentRecursively();
        delete permanent;
        return result;
    }
}


// GPU
#ifdef GPU_AVAILABLE
#include "GPUKernelWrappers.h"
#endif


// Complex
#include "cpuComputeComplex.h"
#ifdef GPU_AVAILABLE
#include "gpuComputeComplex.cuh"
#endif

template <typename C, typename S>
void complexPerman(Matrix<std::complex<S>>* matrix, Settings* settings)
{
    if (settings->mode == Mode::CPU)
    {
        cpuComputeComplex<C, S>(matrix, settings);
    }
    #ifdef GPU_AVAILABLE
    else if (settings->mode == Mode::SingleGPU)
    {
        gpuComputeComplex(matrix, settings);
    }
    #endif
    else
    {
        throw std::runtime_error("The mode you want to calculate the permanent in is unavailable for launch. Terminating...\n");
    }
}


#endif //SUPERMAN_ALLALGORITHMS_H
