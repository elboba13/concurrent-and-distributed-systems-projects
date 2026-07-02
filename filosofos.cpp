// -----------------------------------------------------------------------------
//
// Sistemas concurrentes y Distribuidos.
// Práctica 3. Implementación de algoritmos distribuidos con MPI
//
// Archivo: filosofos-interb.cpp
// Implementación del problema de los filósofos (sin interbloqueo).
// Archivo completo
// Compilar: mpicxx -std=c++11 -o filosofos-interb filosofos.cpp
// Ejecutar:  mpirun -oversubscribe -np 10 ./filosofos-interb
// -----------------------------------------------------------------------------


#include <mpi.h>
#include <thread> // this_thread::sleep_for
#include <random> // dispositivos, generadores y distribuciones aleatorias
#include <chrono> // duraciones (duration), unidades de tiempo
#include <iostream>

using namespace std;
using namespace std::this_thread ;
using namespace std::chrono ;

//Definimos etiquetas
const int TAG_PETICION   = 0;
const int TAG_LIBERACION = 1;

const int
   num_filosofos = 5 ,              // número de filósofos 
   num_filo_ten  = 2*num_filosofos, // número de filósofos y tenedores 
   num_procesos  = num_filo_ten ,   // número de procesos total (por ahora solo hay filo y ten)
   filo_drch = 8;		    // El ultimo filosofo empieza con el tenedor de la derecha

//**********************************************************************
// plantilla de función para generar un entero aleatorio uniformemente
// distribuido entre dos valores enteros, ambos incluidos
// (ambos tienen que ser dos constantes, conocidas en tiempo de compilación)
//----------------------------------------------------------------------

template< int min, int max > int aleatorio()
{
  static default_random_engine generador( (random_device())() );
  static uniform_int_distribution<int> distribucion_uniforme( min, max ) ;
  return distribucion_uniforme( generador );
}

// ---------------------------------------------------------------------

//Posible solución: que un filosofo cambie el orden de los tenedores
void funcion_filosofos( int id )
{
  int id_ten_izq = (id+1)              % num_filo_ten, //id. tenedor izq.
      id_ten_der = (id+num_filo_ten-1) % num_filo_ten; //id. tenedor der.
      int knoc=0;
  while ( true )
  {
    cout << "Filósofo " << id << " solicita ten. izq. " << id_ten_izq << endl;
    // solicitar tenedor izquierdo (bloquea hasta que el tenedor haga Recv)
    MPI_Ssend( &knoc, 1, MPI_INT, id_ten_izq, TAG_PETICION, MPI_COMM_WORLD );

    cout << "Filósofo " << id << " solicita ten. der. " << id_ten_der << endl;
    // solicitar tenedor derecho
    MPI_Ssend( &knoc, 1, MPI_INT, id_ten_der, TAG_PETICION, MPI_COMM_WORLD );

    cout << "Filósofo " << id << " comienza a comer" << endl ;
    sleep_for( milliseconds( aleatorio<10,100>() ) );

    cout << "Filósofo " << id << " suelta ten. izq. " << id_ten_izq << endl;
    // soltar el tenedor izquierdo
    MPI_Ssend( &knoc, 1, MPI_INT, id_ten_izq, TAG_LIBERACION, MPI_COMM_WORLD );

    cout << "Filósofo " << id << " suelta ten. der. " << id_ten_der << endl;
    // soltar el tenedor derecho
    MPI_Ssend( &knoc, 1, MPI_INT, id_ten_der, TAG_LIBERACION, MPI_COMM_WORLD );

    cout << "Filósofo " << id << " comienza a pensar" << endl;
    sleep_for( milliseconds( aleatorio<10,100>() ) );
 }
}
// ---------------------------------------------------------------------
void funcion_filosofos_drch( int id )
{
  int id_ten_izq = (id+1)              % num_filo_ten, //id. tenedor izq.
      id_ten_der = (id+num_filo_ten-1) % num_filo_ten; //id. tenedor der.
      int knoc=0;
  while ( true )
  {
    cout << "Filósofo " << id << " solicita ten. izq. " << id_ten_izq << endl;

    cout << "Filósofo " << id << " solicita ten. der. " << id_ten_der << endl;
    // solicitar tenedor derecho
    MPI_Ssend( &knoc, 1, MPI_INT, id_ten_der, TAG_PETICION, MPI_COMM_WORLD );

    // solicitar tenedor izquierdo (bloquea hasta que el tenedor haga Recv)
    MPI_Ssend( &knoc, 1, MPI_INT, id_ten_izq, TAG_PETICION, MPI_COMM_WORLD );
    
    cout << "Filósofo " << id << " comienza a comer" << endl ;
    sleep_for( milliseconds( aleatorio<10,100>() ) );


    cout << "Filósofo " << id << " suelta ten. der. " << id_ten_der << endl;
    // soltar el tenedor derecho
    MPI_Ssend( &knoc, 1, MPI_INT, id_ten_der, TAG_LIBERACION, MPI_COMM_WORLD );
    
    cout << "Filósofo " << id << " suelta ten. izq. " << id_ten_izq << endl;
    // soltar el tenedor izquierdo
    MPI_Ssend( &knoc, 1, MPI_INT, id_ten_izq, TAG_LIBERACION, MPI_COMM_WORLD );

    cout << "Filósofo " << id << " comienza a pensar" << endl;
    sleep_for( milliseconds( aleatorio<10,100>() ) );
 }
}
// ---------------------------------------------------------------------
void funcion_tenedores( int id )
{
  int valor, id_filosofo ;  // valor recibido, identificador del filósofo
  MPI_Status estado ;       // metadatos de las dos recepciones
  int knoc=0;
  while ( true )
  {
     // 1. Recibir petición de cualquier filósofo
    MPI_Recv( &knoc, 1, MPI_INT, MPI_ANY_SOURCE, TAG_PETICION, MPI_COMM_WORLD, &estado );

    // guardar quién ha cogido el tenedor
    id_filosofo = estado.MPI_SOURCE;
    cout << "Ten. " << id << " ha sido cogido por filo. " << id_filosofo << endl;

    // 2. Recibir liberación del mismo filósofo
    MPI_Recv( &knoc, 1, MPI_INT,id_filosofo, TAG_LIBERACION,MPI_COMM_WORLD, &estado );

    cout << "Ten. " << id << " ha sido liberado por filo. " << id_filosofo << endl;

  }
}
// ---------------------------------------------------------------------

int main( int argc, char** argv )
{
   int id_propio, num_procesos_actual ;

   MPI_Init( &argc, &argv );
   MPI_Comm_rank( MPI_COMM_WORLD, &id_propio );
   MPI_Comm_size( MPI_COMM_WORLD, &num_procesos_actual );


   if ( num_procesos == num_procesos_actual )
   {
      // ejecutar la función correspondiente a 'id_propio'
      if ( id_propio % 2 == 0 )          // si es par
         if(id_propio == 4){
         	funcion_filosofos_drch( id_propio );
         }
         else{
		funcion_filosofos( id_propio ); //   es un filósofo
         }
         	
      else                               // si es impar
         funcion_tenedores( id_propio ); //   es un tenedor
   }
   else
   {
      if ( id_propio == 0 ) // solo el primero escribe error, indep. del rol
      { cout << "el número de procesos esperados es:    " << num_procesos << endl
             << "el número de procesos en ejecución es: " << num_procesos_actual << endl
             << "(programa abortado)" << endl ;
      }
   }

   MPI_Finalize( );
   return 0;
}

// ---------------------------------------------------------------------
