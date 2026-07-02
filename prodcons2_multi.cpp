// -----------------------------------------------------------------------------
//
// Sistemas concurrentes y Distribuidos.
// Práctica 3. Implementación de algoritmos distribuidos con MPI
//
// Archivo: prodcons2_muti.cpp
// Implementación del problema del productor-consumidor con
// un proceso intermedio que gestiona un buffer finito y recibe peticiones
// en orden arbitrario
// (versión con varios productores y consumidores)
// Compilación: mpicxx -std=c++11 -o prodcons2_multi prodcons2_multi.cpp
// Ejecutar: mpirun -oversubscribe -np 10 ./prodcons2_multi
// -----------------------------------------------------------------------------

#include <iostream>
#include <thread> // this_thread::sleep_for
#include <random> // dispositivos, generadores y distribuciones aleatorias
#include <chrono> // duraciones (duration), unidades de tiempo
#include <mpi.h>

using namespace std;
using namespace std::this_thread ;
using namespace std::chrono ;

//Etiquetas
const int etiq_prod=1;
const int etiq_cons=2;


const int
   np   = 4,            // nº productores
   nc   = 5,            // nº consumidores
   num_items  = 20,
   tam_vector = 10,
   k    = num_items / np,
   k_cons = num_items / nc,
   id_buffer = np,              // el buffer es el proceso np (4)
   num_procesos_esperado = np + nc + 1; 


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
// ptoducir produce los numeros en secuencia (1,2,3,....)
// y lleva espera aleatorio
int producir(int id)
{
   static int contador = 0 ;
   sleep_for( milliseconds( aleatorio<10,100>()) );
   contador++ ;
   int valor= id * k + contador -1;
   cout << "Productor ha producido valor " << valor << endl << flush;
   return valor ;
}
// ---------------------------------------------------------------------

void funcion_productor(int id){
   for ( unsigned int i= 0 ; i < k ; i++ ) //Cada productor produce K elementos
   {
      // producir valor
      int valor_prod = producir(id); //Le pasamos el id a la función
      // enviar valor
      cout << "Productor va a enviar valor " << valor_prod << endl << flush;
      MPI_Ssend( &valor_prod, 1, MPI_INT, id_buffer, etiq_prod, MPI_COMM_WORLD ); //Usamos la etiqueta de los productores
   }
}
// ---------------------------------------------------------------------

void consumir( int valor_cons )
{
   // espera bloqueada
   sleep_for( milliseconds( aleatorio<110,200>()) );
   cout << "Consumidor ha consumido valor " << valor_cons << endl << flush ;
}
// ---------------------------------------------------------------------

void funcion_consumidor(int id)
{
   int         peticion,
               valor_rec = 1 ;
   MPI_Status  estado ;
   
   
   for( unsigned int i=0 ; i < k_cons; i++ )
   {
      //Enviamos petición a buffer
      MPI_Ssend( &peticion,  1, MPI_INT, id_buffer, etiq_cons, MPI_COMM_WORLD);
      
      //Recibir valor
      MPI_Recv ( &valor_rec, 1, MPI_INT, id_buffer, etiq_prod, MPI_COMM_WORLD,&estado );
      cout << "Consumidor: " << id <<   "ha recibido valor " << valor_rec << endl << flush ;
      consumir( valor_rec );
   }
}
// ---------------------------------------------------------------------

void funcion_buffer()
{
   int        buffer[tam_vector],      // buffer con celdas ocupadas y vacías
              valor,                   // valor recibido o enviado
              primera_libre       = 0, // índice de primera celda libre
              primera_ocupada     = 0, // índice de primera celda ocupada
              num_celdas_ocupadas = 0; // número de celdas ocupadas
   MPI_Status estado;                 // metadatos del mensaje recibido
   int etiq_aceptable=-1;
   for( unsigned int i=0 ; i < num_items*2 ; i++ )
   {
      // 1. determinar si puede enviar solo prod., solo cons, o todos (espera selectiva)

      if ( num_celdas_ocupadas == 0 ){               // si buffer vacío
         etiq_aceptable = etiq_prod;
      }
      else if ( num_celdas_ocupadas == tam_vector ){ // si buffer lleno
         etiq_aceptable = etiq_cons;
      }
      else {                                        // si no vacío ni lleno
         etiq_aceptable = MPI_ANY_TAG;
       }
      // 2. recibir un mensaje del emisor o emisores aceptables (NUNCA HACEMOS RECV ANTES DE LA ESPERA SELECTIVA)

      MPI_Recv( &valor, 1, MPI_INT, 
      			MPI_ANY_SOURCE, // Cualquier proceso
      			etiq_aceptable, // De esta etiqueta
      			 MPI_COMM_WORLD, &estado ); //Usamos etiqueta

      // 3. procesar el mensaje recibido

      switch( estado.MPI_TAG ) // leer emisor del mensaje en metadatos
      {
         case etiq_prod: // si ha sido el productor: insertar en buffer
            buffer[primera_libre] = valor ;
            primera_libre = (primera_libre+1) % tam_vector ;
            num_celdas_ocupadas++ ;
            cout << "Buffer ha recibido valor " << valor << endl ;
            break;

         case etiq_cons: // si ha sido el consumidor: extraer y enviarle
            valor = buffer[primera_ocupada] ;
            primera_ocupada = (primera_ocupada+1) % tam_vector ;
            num_celdas_ocupadas-- ;
            cout << "Buffer va a enviar valor " << valor << endl ;
            MPI_Ssend( &valor, 1, MPI_INT, estado.MPI_SOURCE, etiq_prod, MPI_COMM_WORLD);
            break;
      }
   }
}

// ---------------------------------------------------------------------

int main( int argc, char *argv[] )
{
   int id_propio, num_procesos_actual;

   // inicializar MPI, leer identif. de proceso y número de procesos
   MPI_Init( &argc, &argv );
   MPI_Comm_rank( MPI_COMM_WORLD, &id_propio );
   MPI_Comm_size( MPI_COMM_WORLD, &num_procesos_actual );

   if ( num_procesos_esperado == num_procesos_actual )
   {
      // ejecutar la operación apropiada a 'id_propio'
      if ( id_propio < np ) //Productores [0,1,2,3]
         funcion_productor(id_propio);
      else if ( id_propio == np ) //Buffer == 4 
         funcion_buffer();
      else{			 //Resto son consumidores
   	 int id_logico = id_propio - nc; //Obtenemos su identificador "lógico"  
         funcion_consumidor(id_logico);
      }
   }
   else{
      if ( id_propio == 0 ) // solo el primero escribe error, indep. del rol
      { cout << "el número de procesos esperados es:    " << num_procesos_esperado << endl
             << "el número de procesos en ejecución es: " << num_procesos_actual << endl
             << "(programa abortado)" << endl ;
      }
   }

   // al terminar el proceso, finalizar MPI
   MPI_Finalize( );
   return 0;
}
