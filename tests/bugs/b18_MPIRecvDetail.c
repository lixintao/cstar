/* Issue 40: when MPI_Recv halts because the message is longer than the receive buffer,
   the simulator shows the message's source, tag, length and type.
   EXPECT-HALT
   EXPECT: the message from rank 0, tag 7, has 5 value(s) of type MPI_INT; the receive allows 3 value(s) of type MPI_INT */
/* CSTAR: MPI ON */
ARCHITECTURE LINE(2);
#include <mpi.h>
int a[5], b[3], rank;
MPI_Status status;
main() {
  MPI_Init();
  MPI_Comm_rank(MPI_COMM_WORLD, &rank);
  if (rank == 0) MPI_Send(a, 5, MPI_INT, 1, 7, MPI_COMM_WORLD);
  else MPI_Recv(b, 3, MPI_INT, 0, 7, MPI_COMM_WORLD, &status);
  MPI_Finalize();
}
