/* A cast of a global in an MPI process must read that process's own copy (Fig 10.5).
   EXPECT: rank 3 ok */
/* CSTAR: MPI ON */
ARCHITECTURE TORUS(2);
#include <mpi.h>
int myrank, done, k;
float f;
boolean more;
main( ) {
   MPI_Init( );
   MPI_Comm_rank(MPI_COMM_WORLD, &myrank);
   done = 1; f = 2.5;
   more = ! (boolean) done;
   k = (int) f;
   if (!more && k == 2) cout << "rank " << myrank << " ok" << endl;
   MPI_Finalize( );
}
