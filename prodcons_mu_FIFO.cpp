//Problema multiples productores y consumidores 
//Enfoque FIFO
//Compilar: g++ -std=c++11 -pthread -I. -o ejecutable_exe f1.cpp scd.cpp

#include <iostream>
#include <iomanip>
#include <cassert>
#include <random>
#include <thread>
#include "scd.h"

using namespace std ;
using namespace scd ;

constexpr int
   num_items = 15 ;   // número de items a producir/consumir

   //int siguiente_dato = 0 ; // siguiente valor a devolver en 'producir_dato'
   
constexpr int               
   min_ms    = 5,     // tiempo minimo de espera en sleep_for
   max_ms    = 20 ;   // tiempo máximo de espera en sleep_for


mutex
   mtx ;                 // mutex de escritura en pantalla
//-----------------------------------------------------------------------------
//				VARIABLES PROPIAS
//-----------------------------------------------------------------------------

unsigned cont_prod[num_items] = {0}; // contadores de verificación: producidos
unsigned cont_cons[num_items] = {0}; // contadores de verificación: consumidos
const unsigned nc=5; 			     //Número consumidores
const unsigned np=5; 	 	    //Número productores
const unsigned p=num_items/np;
const unsigned c=num_items/nc;
unsigned num_producidos[np]={0};   //Array que contiene el num de producidos de cada hebra
unsigned primera_libre=0;	  //Indices FIFO
unsigned primera_ocupada=0;
//NOTA: Este array NO necesita de ex_mutua ya que cada productor accederá unicamente a su celda
//NOTA: Los indices tampoco necesitand de ex_mutua (al contrario que LIFO) pues el monitor asegura que solo 1 productor/consumidor se ejecuta a la vez

//**********************************************************************
// funciones comunes a las dos soluciones (fifo y lifo)
//----------------------------------------------------------------------

int producir_dato( unsigned i )
{
   
   this_thread::sleep_for( chrono::milliseconds( aleatorio<min_ms,max_ms>() ));
   const int valor_producido = i*p + num_producidos[i] ; //Calculamos siguiente valor
   num_producidos[i]++;
   mtx.lock();
   cout << "hebra productora, produce " << valor_producido << endl << flush ;
   mtx.unlock();
   cont_prod[valor_producido]++ ;
   return valor_producido ;
}
//----------------------------------------------------------------------

void consumir_dato( unsigned valor_consumir )
{
   if ( num_items <= valor_consumir )
   {
      cout << " valor a consumir === " << valor_consumir << ", num_items == " << num_items << endl ;
      assert( valor_consumir < num_items );
   }
   cont_cons[valor_consumir] ++ ;
   this_thread::sleep_for( chrono::milliseconds( aleatorio<min_ms,max_ms>() ));
   mtx.lock();
   cout << "                  hebra consumidora, consume: " << valor_consumir << endl ;
   mtx.unlock();
}
//----------------------------------------------------------------------

void test_contadores()
{
   bool ok = true ;
   cout << "comprobando contadores ...." << endl ;

   for( unsigned i = 0 ; i < num_items ; i++ )
   {
      if ( cont_prod[i] != 1 )
      {
         cout << "error: valor " << i << " producido " << cont_prod[i] << " veces." << endl ;
         ok = false ;
      }
      if ( cont_cons[i] != 1 )
      {
         cout << "error: valor " << i << " consumido " << cont_cons[i] << " veces" << endl ;
         ok = false ;
      }
   }
   if (ok)
      cout << endl << flush << "solución (aparentemente) correcta." << endl << flush ;
}

// *****************************************************************************
// clase para monitor buffer, version FIFO, semántica SC, multiples prod/cons

class ProdConsSU1 : public HoareMonitor
{
 private:
 static const int           // constantes ('static' ya que no dependen de la instancia)
   num_celdas_total = 10;   //   núm. de entradas del buffer
 int                        // variables permanentes
   buffer[num_celdas_total],//   buffer de tamaño fijo, con los datos
   num_actuales ;          // Variable global que maneja el nº de actuales en el buffer

 CondVar                    // colas condicion:
   ocupadas,                //  cola donde espera el consumidor (n>0)
   libres ;                 //  cola donde espera el productor  (n<num_celdas_total)

 public:                    // constructor y métodos públicos
   ProdConsSU1() ;             // constructor
   int  leer();                // extraer un valor (sentencia L) (consumidor)
   void escribir( int valor ); // insertar un valor (sentencia E) (productor)
} ;
// -----------------------------------------------------------------------------

ProdConsSU1::ProdConsSU1(  )
{
   num_actuales = 0 ;
   ocupadas      = newCondVar();
   libres        = newCondVar();
}
// -----------------------------------------------------------------------------
// función llamada por el consumidor para extraer un dato

int ProdConsSU1::leer(  )
{
   // esperar bloqueado hasta que 0 < primera_libre
   if ( num_actuales == 0 ) //Preguntar pq vale con if (no sería mejor while?)
      ocupadas.wait();

   //cout << "leer: ocup == " << primera_libre << ", total == " << num_celdas_total << endl ;
   assert( 0 < num_actuales  );

   // hacer la operación de lectura, actualizando estado del monitor
   const int valor = buffer[primera_ocupada] ;
   primera_ocupada=(primera_ocupada +1 ) % num_celdas_total;
   num_actuales--;
   
   
   // señalar al productor que hay un hueco libre, por si está esperando
   libres.signal();

   // devolver valor
   return valor ;
}
// -----------------------------------------------------------------------------

void ProdConsSU1::escribir( int valor )
{
   // esperar bloqueado hasta que primera_libre < num_celdas_total
   if ( num_actuales == num_celdas_total ) 
      libres.wait();

   //cout << "escribir: ocup == " << primera_libre << ", total == " << num_celdas_total << endl ;
   assert( num_actuales < num_celdas_total );

   // hacer la operación de inserción, actualizando estado del monitor
   buffer[primera_libre] = valor ;
   primera_libre=(primera_libre + 1) % num_celdas_total;
   num_actuales++;

   // señalar al consumidor que ya hay una celda ocupada (por si esta esperando)
   ocupadas.signal();
}
// *****************************************************************************
// funciones de hebras

void funcion_hebra_productora( MRef<ProdConsSU1> monitor, unsigned i )
{
   for( unsigned j = 0 ; j < p ; j++ )	//Cada hebra va a producir p datos
   {
      int valor = producir_dato( i ) ; //Añadimos indice de que productor esta produciendo
      monitor->escribir( valor );
   }
}
// -----------------------------------------------------------------------------

void funcion_hebra_consumidora( MRef<ProdConsSU1>  monitor )
{
   for( unsigned i = 0 ; i < c ; i++ )
   {
      int valor = monitor->leer();
      consumir_dato( valor ) ;
   }
}
// -----------------------------------------------------------------------------

int main()
{
   cout << "--------------------------------------------------------------------" << endl
        << "Problema del productor-consumidor únicos (Monitor SU, buffer FIFO). " << endl
        << "--------------------------------------------------------------------" << endl
        << flush ;

   // crear monitor  ('monitor' es una referencia al mismo, de tipo MRef<...>)
   MRef<ProdConsSU1> monitor = Create<ProdConsSU1>();

   // crear y lanzar las hebras
   thread productores[np], consumidores[nc]; //Creamos arrays de hebras
          
   for(int i=0;i<np;i++){
   	productores[i]=thread(funcion_hebra_productora,monitor, i);
   }
   
   for(int i=0;i<nc;i++){
   	consumidores[i]=thread(funcion_hebra_consumidora, monitor);
   }
   // esperar a que terminen las hebras
   for (int i = 0; i < np; i++){
   	productores[i].join();
   }
    
   for (int i = 0; i < nc; i++){
	consumidores[i].join();
   }

   test_contadores() ;
}
