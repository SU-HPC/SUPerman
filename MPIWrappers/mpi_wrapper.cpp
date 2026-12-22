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

#include <mpi.h>
#include "mpi_wrapper.h"


extern "C" void initMPI(int *argc, char ***argv)
{
    MPI_Init(argc, argv);
}

extern "C" void mpiCommRank(MPI_Comm comm, int* rank)
{
    MPI_Comm_rank(comm, rank);
}

extern "C" void mpiCommSize(MPI_Comm comm, int* size)
{
    MPI_Comm_size(comm, size);
}

extern "C" void finalizeMPI()
{
    MPI_Finalize();
}

extern "C" void mpiBarrier(MPI_Comm comm)
{
    MPI_Barrier(comm);
}

extern "C" void mpiReduce(const void *sendbuf, void *recvbuf, int count, MPI_Datatype datatype, MPI_Op op, int root, MPI_Comm comm)
{
    MPI_Reduce(sendbuf, recvbuf, count, datatype, op, root, comm);
}

extern "C" void mpiAllReduce(const void *sendbuf, void *recvbuf, int count, MPI_Datatype datatype, MPI_Op op, MPI_Comm comm)
{
    MPI_Allreduce(sendbuf, recvbuf, count, datatype, op, comm);
}

extern "C" void mpiAllGather(const void* sendbuf, int sendCount, MPI_Datatype sendType, void* recvbuf, int recvCount, MPI_Datatype recvType, MPI_Comm comm)
{
    MPI_Allgather(sendbuf, sendCount, sendType, recvbuf, recvCount, recvType, comm);
}

extern "C" void mpiAllGatherV(const void *sendbuf, int sendcount, MPI_Datatype sendtype, void *recvbuf, const int *recvcounts, const int *displs, MPI_Datatype recvtype, MPI_Comm comm)
{
    MPI_Allgatherv(sendbuf, sendcount, sendtype, recvbuf, recvcounts, displs, recvtype, comm);
}

extern "C" MPI_Comm getMPI_COMM_WORLD()
{
    return MPI_COMM_WORLD;
}

extern "C" MPI_Datatype getMPI_DOUBLE()
{
    return MPI_DOUBLE;
}

extern "C" MPI_Datatype getMPI_INT()
{
    return MPI_INT;
}

extern "C" MPI_Datatype getMPI_BYTE()
{
    return MPI_BYTE;
}

extern "C" MPI_Op getMPI_SUM()
{
    return MPI_SUM;
}
