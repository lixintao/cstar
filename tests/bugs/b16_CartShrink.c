/* Issue 49: MPI_Cart_create may build a grid smaller than MPI_COMM_WORLD; the excluded
   ranks receive MPI_COMM_NULL.
   EXPECT: in grid 4 */
/* CSTAR: MPI ON */
ARCHITECTURE HYPERCUBE(3);
#include <mpi.h>
int myrank, dims[2], periods[2], ingrid, total;
MPI_Comm grid;
main() {
  MPI_Init();
  MPI_Comm_rank(MPI_COMM_WORLD, &myrank);
  dims[0] = 2; dims[1] = 2; periods[0] = 0; periods[1] = 0;
  MPI_Cart_create(MPI_COMM_WORLD, 2, dims, periods, 0, &grid);
  if (grid != MPI_COMM_NULL) ingrid = 1; else ingrid = 0;
  MPI_Reduce(&ingrid, &total, 1, MPI_INT, MPI_SUM, 0, MPI_COMM_WORLD);
  if (myrank == 0) cout << "in grid " << total << endl;
  MPI_Finalize();
}
