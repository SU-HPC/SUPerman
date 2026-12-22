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

#ifndef SUPERMAN_ALGORITHMSELECTOR_H
#define SUPERMAN_ALGORITHMSELECTOR_H

#include "AllAlgorithms.h"
#include "Matrix.h"
#include "SparseMatrix.h"
#include "Settings.h"
#include "Result.h"
#include <fstream>
#include "mpi_wrapper.h"


template <class C, class S>
class AlgorithmSelector
{
public:
    typedef Result (*Algorithm)(Matrix<S>* matrix, Settings* settings);

public:
    static AlgorithmSelector<C, S>::Algorithm selectAlgorithm(Matrix<S>* matrix, Settings* settings, unsigned biggestComponentSize);
};


template<class C, class S>
typename AlgorithmSelector<C, S>::Algorithm AlgorithmSelector<C, S>::selectAlgorithm(Matrix<S> *matrix, Settings *settings, unsigned biggestComponentSize)
{
    #ifdef GPU_AVAILABLE
    if (settings->algorithm == AlgorithmEnds && settings->mode != Mode::CPU)
    {
        std::stringstream stream;
        if ((matrix->nov * matrix->sparsity / 100 <= 6) || (biggestComponentSize <= 41) || (biggestComponentSize <= (matrix->nov - 3)))
        {
            settings->algorithm = XREGISTERMSHARED;
            stream << "SELECTED ALGORITHM IS: xregister_mshared" << std::endl;
            print(stream, settings->rank, settings->PID, 1);
        }
        else
        {
            settings->algorithm = REGEFFICIENTCODEGENERATION;
            stream << "SELECTED ALGORITHM IS: register_efficient_code_generation" << std::endl;
            print(stream, settings->rank, settings->PID, 1);
        }
    }
    #endif

    if (settings->PID == 1)
    {
        if (settings->algorithm == NAIVECODEGENERATION || settings->algorithm == REGEFFICIENTCODEGENERATION)
        {
            recompilationStatus(settings->pipe, 1, settings->rank);
        }
        else
        {
            recompilationStatus(settings->pipe, 0, settings->rank);
        }
    }

    // cpu
    if (settings->mode == Mode::CPU)
    {
        if (matrix->sparsity < 30)  // sparse
        {
            sparse = true;
            return cpuSPNaivePerman<C, S>;
        }
        else                        // dense
        {
            return cpuDPNaivePerman<C, S>;
        }
    }

    // gpu-mpi
    if (
           (settings->algorithm != XREGISTERMSHARED && settings->algorithm != XREGISTERMGLOBAL && matrix->sparsity < 30) 
        ||  settings->algorithm == NAIVECODEGENERATION || settings->algorithm == REGEFFICIENTCODEGENERATION
        ||  settings->algorithm == APPROXIMATION
    ) // sparse
    {
        sparse = true;
        #ifdef GPU_AVAILABLE
        if (settings->mode == Mode::SingleGPU)
        {
            return gpuSPSingleGPU<C, S>;
        }
        if (settings->mode == Mode::MultiGPU)
        {
            return gpuSPMultiGPU<C, S>;
        }
        #endif
        #ifdef MPI_AVAILABLE
        if (settings->mode == Mode::MultiGPUMPI)
        {
            return gpuSPMultiGPUMPI<C, S>;
        }
        #endif
    }
    else // dense
    {
        #ifdef GPU_AVAILABLE
        if (settings->mode == Mode::SingleGPU)
        {
            return gpuDPSingleGPU<C, S>;
        }
        if (settings->mode == Mode::MultiGPU)
        {
            return gpuDPMultiGPU<C, S>;
        }
        #endif
        #ifdef MPI_AVAILABLE
        if (settings->mode == Mode::MultiGPUMPI)
        {
            return gpuDPMultiGPUMPI<C, S>;
        }
        #endif
    }
    throw std::runtime_error("The mode you want to calculate the permanent in is unavailable for launch. Terminating...\n");
}


#endif //SUPERMAN_ALGORITHMSELECTOR_H
