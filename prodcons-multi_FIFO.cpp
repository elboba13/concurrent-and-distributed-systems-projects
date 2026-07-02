#include <iostream>
#include <cassert>
#include <thread>
#include <mutex>
#include <random>
#include "scd.h"

using namespace std ;
using namespace scd ;

//**********************************************************************
// Variables globales

const unsigned num_items = 80;      // número de items
const unsigned tam_vec   = 10;      // tamaño del buffer
const unsigned np = 4;	    // número de hebras productoras
const unsigned nc =4;	    // número de henbras consumirdoras
const unsigned p=num_items/np;    //número de elementos que produce cada productor
const unsigned c=num_items/nc;

unsigned buffer[tam_vec];   // buffer intermedio
unsigned items_prod[np]={0};    // array que indica el num_items producidos por cada hebra		

unsigned cont_prod[num_items] = {0};      // verificación: veces producido
unsigned cont_cons[num_items] = {0};      // verificación: veces consumido
//unsigned siguiente_dato       = 0;        // próximo dato a producir

unsigned primera_libre=0;
unsigned primera_ocupada=0;

//Inicializamos semáforos
Semaphore libres(tam_vec), ocupadas(0);
Semaphore escribiendo(1), consumiendo(1); //Semáforos exclusión mutua, puesto que ya hay varios productores o consumidores
//Nota:consumiendo esta a 1 ya que para que pueda consumir, se ha tenido q escribir 1 elemento, es decir, habra minimo 1 ocupada

//**********************************************************************
// funciones comunes a las dos soluciones (fifo y lifo) (modificadas para permitir multiples consumidores/productores según indice)
//----------------------------------------------------------------------

unsigned producir_dato(unsigned i)
{
   this_thread::sleep_for( chrono::milliseconds( aleatorio<20,100>() ));
   const unsigned dato_producido = i*p + items_prod[i]; //Calculamos que valor tiene q producir
   cont_prod[dato_producido] ++ ;
   items_prod[i]++;		//Incrementamos el num d items producidos
   cout << "producido: " << dato_producido <<" por hebra: " << i << endl << flush ;
   return dato_producido ;
}
//----------------------------------------------------------------------

void consumir_dato( unsigned dato, unsigned i )
{
   assert(dato < num_items); 
   cont_cons[dato] ++ ;
   this_thread::sleep_for( chrono::milliseconds( aleatorio<20,100>() ));

   cout << "                  consumido: " << dato << " por hebra: " << i << endl ;

}


//----------------------------------------------------------------------

void test_contadores()
{
   bool ok = true ;
   cout << "comprobando contadores ...." ;
   for( unsigned i = 0 ; i < num_items ; i++ )
   {  if ( cont_prod[i] != 1 )
      {  cout << "error: valor " << i << " producido " << cont_prod[i] << " veces." << endl ;
         ok = false ;
      }
      if ( cont_cons[i] != 1 )
      {  cout << "error: valor " << i << " consumido " << cont_cons[i] << " veces" << endl ;
         ok = false ;
      }
   }
   if (ok)
      cout << endl << flush << "solución (aparentemente) correcta." << endl << flush ;
}

//----------------------------------------------------------------------

void  funcion_hebra_productora( unsigned i )
{
   for( unsigned j = 0 ; j < p ; j++ ) //Cada hebra va a producir p datos
   {
      unsigned dato = producir_dato(i) ;
      sem_wait(libres);                    // espera hasta tener 1 hueco y lo reserva
      sem_wait(escribiendo);		   // asegura que solo 1 proceso escriba en el buffer a la vez
      
      buffer[primera_libre] = dato;        // insertar dato
      primera_libre = (primera_libre + 1) % tam_vec;  // avanzar índice circular
      
      sem_signal(escribiendo);		   //asegura que otro proceso ya pueda escribir en el buffer
      sem_signal(ocupadas);                // anunciar que hay 1 ítem disponible
   }
}

//----------------------------------------------------------------------

void funcion_hebra_consumidora( unsigned i )
{
   for( unsigned j = 0 ; j < c ; j++ )  //Cada hebra va a consumir c datos
   {
      sem_wait(ocupadas);		//esperamos hasta tener al menos 1 posición ocupada de la cual leer
      sem_wait(consumiendo);            //protegemos los indices compartidos
      
      unsigned dato=buffer[primera_ocupada]; //extreamos dato
      primera_ocupada=(primera_ocupada+1) % tam_vec;   //actualizamos indice
      
      sem_signal(consumiendo);
      sem_signal(libres);		//liberamos el semáforo
      consumir_dato( dato, i);		//consumimos el dato
    }
}
//----------------------------------------------------------------------

int main()
{
   cout << "-----------------------------------------------------------------" << endl
        << "Problema de los productores-consumidores (solución FIFO)." << endl
        << "------------------------------------------------------------------" << endl
        << flush ;

   assert(num_items % np ==0 && num_items % nc ==0); //Nos aseguramos de que seán multiplos
   
   //Creamos los vectores de hebras
   thread productoras[np], consumidoras[nc];
   
   //Ponemos las hebras a funcionar
   for(unsigned i=0;i<np;i++){
   	productoras[i]=thread(funcion_hebra_productora,i);
   }
   
   for(unsigned i=0;i<nc;i++){
   	consumidoras[i]=thread( funcion_hebra_consumidora,i);
   }

   //Esperamos a que terminen todas las hebras
   for(unsigned i=0;i<np;i++){
   	productoras[i].join();
   }
   for(unsigned i=0;i<nc;i++){
   	consumidoras[i].join();
   }

   test_contadores();
}
