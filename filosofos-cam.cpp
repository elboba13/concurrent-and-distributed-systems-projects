// -----------------------------------------------------------------------------
//
// Sistemas concurrentes y Distribuidos.
// Práctica 3. Implementación de algoritmos distribuidos con MPI
//
// Archivo: filosofos-interb.cpp
// Implementación del problema de los filósofos (con camarero).
// Archivo completo
// Compilar: mpicxx -std=c++11 -o filosofos-cam filosofos-cam.cpp  
// Ejecutar: mpirun -oversubscribe -np 11 ./filosofos-cam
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
const int etiq_peticion   = 0;
const int etiq_liberar = 1;
const int etiq_asiento=2;
const int etiq_levantar=3;

const int
   max_sentados  =4 ,
   num_filosofos = 5 ,              // número de filósofos 
   num_filo_ten  = 2*num_filosofos, // número de filósofos y tenedores 
   num_procesos  = num_filo_ten +1 ;   // número de procesos total (filo + ten + camarero)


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

void funcion_filosofos( int id )
{
  int id_ten_izq = (id+1)              % num_filo_ten, //id. tenedor izq.
      id_ten_der = (id+num_filo_ten-1) % num_filo_ten; //id. tenedor der.
      int knoc=0;
      int permiso=0;
      int id_camarero=num_procesos -1;
  while ( true )
  {
  
    //solicitar asiento
    cout << "Filósofo solicita asiento al camarero" << endl;
    MPI_Ssend( &permiso,1,MPI_INT, id_camarero, etiq_asiento, MPI_COMM_WORLD);
    
    //COGER TENEDORES
    
    // solicitar tenedor izquierdo (bloquea hasta que el tenedor haga Recv)
    cout << "Filósofo " << id << " solicita ten. izq. " << id_ten_izq << endl;
    MPI_Ssend( &knoc, 1, MPI_INT, id_ten_izq, etiq_peticion, MPI_COMM_WORLD );

    cout << "Filósofo " << id << " solicita ten. der. " << id_ten_der << endl;
    // solicitar tenedor derecho
    MPI_Ssend( &knoc, 1, MPI_INT, id_ten_der, etiq_peticion, MPI_COMM_WORLD );

    cout << "Filósofo " << id << " comienza a comer" << endl ;
    sleep_for( milliseconds( aleatorio<10,100>() ) );

    //SOLTAR TENEDORES
    cout << "Filósofo " << id << " suelta ten. izq. " << id_ten_izq << endl;
    // soltar el tenedor izquierdo
    MPI_Ssend( &knoc, 1, MPI_INT, id_ten_izq, etiq_liberar, MPI_COMM_WORLD );

    cout << "Filósofo " << id << " suelta ten. der. " << id_ten_der << endl;
    // soltar el tenedor derecho
    MPI_Ssend( &knoc, 1, MPI_INT, id_ten_der, etiq_liberar, MPI_COMM_WORLD );

    //abandonar mesa
    MPI_Ssend(& knoc, 1, MPI_INT, id_camarero, etiq_levantar,MPI_COMM_WORLD);
    //no tenemos q esperar ninguna confirmación para levantarnos
    
    //pensar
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
    MPI_Recv( &knoc, 1, MPI_INT, MPI_ANY_SOURCE, etiq_peticion, MPI_COMM_WORLD, &estado );

    // guardar quién ha cogido el tenedor
    id_filosofo = estado.MPI_SOURCE;
    cout << "Ten. " << id << " ha sido cogido por filo. " << id_filosofo << endl;

    // 2. Recibir liberación del mismo filósofo
    MPI_Recv( &knoc, 1, MPI_INT,id_filosofo, etiq_liberar,MPI_COMM_WORLD, &estado );

    cout << "Ten. " << id << " ha sido liberado por filo. " << id_filosofo << endl;

  }
}
// ---------------------------------------------------------------------
void funcion_camarero()
{
    int n_sentados = 0;
    int knoc = 0;        // valor sin importancia
    MPI_Status estado;

    while (true) {
        int etiq_aceptable;

        // Espera selectiva:
        if (n_sentados == max_sentados) {	            // solo aceptamos levantarse

            etiq_aceptable = etiq_levantar; 
        } 
        else{					   // podemos aceptar asiento o levantarse
            etiq_aceptable = MPI_ANY_TAG;
        }

        // Recibimos de cualquier filósofo, pero solo etiquetas aceptables
        MPI_Recv(&knoc, 1, MPI_INT, MPI_ANY_SOURCE, etiq_aceptable, MPI_COMM_WORLD, &estado);

        switch (estado.MPI_TAG) {
            case etiq_asiento:
                // un filósofo se sienta
                n_sentados++;
                break;

            case etiq_levantar:
                // un filósofo se levanta
                n_sentados--;
                break;
        }
    }
}

// ---------------------------------------------------------------------

int main( int argc, char** argv )
{
   int id_propio, num_procesos_actual ;

   MPI_Init( &argc, &argv );
   MPI_Comm_rank( MPI_COMM_WORLD, &id_propio );
   MPI_Comm_size( MPI_COMM_WORLD, &num_procesos_actual );


   if (num_procesos == num_procesos_actual) {
    if (id_propio == num_procesos - 1) {
        // último proceso → camarero
        funcion_camarero();
    }
    else if (id_propio % 2 == 0) {
        // pares (0,2,4,6,8) → filósofos
        funcion_filosofos(id_propio);
    }
    else {
        // impares (1,3,5,7,9) → tenedores
        funcion_tenedores(id_propio);
    }
   }
   else{
      if ( id_propio == 0 ){ // solo el primero escribe error, indep. del rol
      cout << "el número de procesos esperados es:    " << num_procesos << endl
             << "el número de procesos en ejecución es: " << num_procesos_actual << endl
             << "(programa abortado)" << endl ;
      }
   }
   MPI_Finalize( );
   return 0;
}


   

// ---------------------------------------------------------------------
