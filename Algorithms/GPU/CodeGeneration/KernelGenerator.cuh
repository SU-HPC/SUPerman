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

#ifndef SUPERMAN_KERNELGENERATOR_CUH
#define SUPERMAN_KERNELGENERATOR_CUH

#include <string>
#include "omp.h"
#include "cuda_runtime.h"
#include <errno.h>
#include <fstream>
#include <cstring>
#include <iostream>
#include <iomanip>
#include <limits>
#ifdef MPI_AVAILABLE
#include "mpi_wrapper.h"
#endif


template <class C, class S>
class KernelGenerator
{
public:
    KernelGenerator(S* mat, int nov, C* x, Settings& settings);

    KernelGenerator(const KernelGenerator& other) = delete;
    KernelGenerator& operator=(const KernelGenerator& other) = delete;
    KernelGenerator(KernelGenerator&& other) = delete;
    KernelGenerator& operator=(KernelGenerator&& other) = delete;

    std::string generateNaiveKernelCode();
    std::string generateUTOrderedKernelCode(int& k);

private:
    /*          NAIVE KERNEL CODE           */
    void prodReduce();

    // col kernel
    void colKernel(int col, bool columnIncluded);
    void colKernelFuncSign(int col, bool columnIncluded, std::string& colKernel);
    void colKernelRegUpdts(int col, bool columnIncluded, std::string& colKernel);
    void colKernelProdReduce(std::string& colKernel);

    // global kernel
    void globalKernel();
    void globKernelRegInit(std::string& globalKernel);
    void globKernelRegUpdts(std::string& globalKernel);
    void globKernelSwitchCase(std::string& globalKernel);
    /*          NAIVE KERNEL CODE           */


    /*          UT ORDERED KERNEL CODE           */
    void determineRegisterArea(int& k, int& c);
    unsigned determineNumberOfThreads(int nregisters);

    void prodReduce_ut(int k);

    // col kernel
    void colKernel_ut(int k, int c, int col, bool columnIncluded);
    void colKernelFuncSign_ut(int k, int c, int col, bool columnIncluded, std::string& colKernel);
    void colKernelRegUpdts_ut(int k, int c, int col, bool columnIncluded, std::string& colKernel);
    void colKernelProdReduce_ut(int k, std::string& colKernel);

    // global kernel
    void globalKernel_ut(int k, int c);
    void globKernelRegInit_ut(int k, std::string& globalKernel);
    void globKernelRegUpdts_ut(int k, std::string& globalKernel);
    void globKernelGlobalProdInit_ut(int k, std::string& globalKernel);
    void globKernelSwitchCase_ut(int k, int c, std::string& globalKernel);
    /*          UT ORDERED KERNEL CODE           */

private:
    S* m_Mat; // col major
    int m_Nov;
    C* m_X;
    Settings& m_Settings;
    std::string m_File;
};


template <class C, class S>
KernelGenerator<C, S>::KernelGenerator(S* mat, int nov, C* x, Settings& settings)
:   m_Mat(mat),
    m_Nov(nov),
    m_X(x),
    m_Settings(settings)
{

}

template <class T>
std::string toExactString(T val)
{
    std::stringstream stream;
    stream << std::setprecision(std::numeric_limits<T>::max_digits10) << val;
    return stream.str();
}

#include "NaiveKernelCodeGen.cuh"
#include "UTOrderedKernelCodeGen.cuh"

template <class C, class S>
void generateKernels(int& k, S* mat, C* x, int nov, Settings& settings)
{
    if (settings.PID == 1)
    {
        S* matTransposed = new S[nov * nov];
        for (int i = 0; i < nov; ++i)
        {
            for (int j = 0; j < nov; ++j)
            {
                matTransposed[j * nov + i] = mat[i * nov + j];
            }
        }

        double start = omp_get_wtime();
        std::stringstream stream;
        stream << "************KERNELS ARE BEING GENERATED************" << std::endl;
        print(stream, settings.rank, settings.PID, 1);
        KernelGenerator<C, S> kernelGenerator(matTransposed, nov, x, settings);
        std::string kernel;
        if (settings.algorithm == NAIVECODEGENERATION)
        {
            kernel = kernelGenerator.generateNaiveKernelCode();
            k = nov;
        }
        else if (settings.algorithm == REGEFFICIENTCODEGENERATION)
        {
            kernel = kernelGenerator.generateUTOrderedKernelCode(k);
        }

        if (settings.rank == 0)
        {
            std::string kernelFile = settings.REPO_DIR + "Algorithms/GPU/CodeGeneration/generatedKernels.cuh";
            std::ofstream kernelWriter;
            try
            {
                kernelWriter.exceptions(std::ios::badbit | std::ios::failbit);
                kernelWriter.open(kernelFile);
            } 
            catch(std::exception &e)
            {
                throw std::runtime_error("File to generate codes into cannot be opened.\n  what(): "
                        + std::string(e.what()) + "\n  errno : "
                        + strerror(errno) + "!\n");
            }
            kernelWriter << kernel << std::flush;
            kernelWriter.close();
        }
        double end = omp_get_wtime();
        stream = std::stringstream();
        stream << "Kernel generation took: " << end - start << " seconds." << std::endl;
        print(stream, settings.rank, settings.PID, 1);

        delete[] matTransposed;
        writePipe(settings.pipe, k, settings.rank);

        #ifdef MPI_AVAILABLE
            finalizeMPI();
        #endif
        exit(0);
    }
    k = readPipe(settings.pipe, settings.rank);
}


#endif //SUPERMAN_KERNELGENERATOR_CUH
