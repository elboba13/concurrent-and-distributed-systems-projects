#include <iostream>
#include <cassert>
#include <thread>
#include <mutex>
#include <random>
#include "scd.h"
//Compilar con g++ -std=c++11 -pthread -I. -o ejecutable_exe f1.cpp scd.cpp
using namespace std ;
using namespace scd ;

//**********************************************************************
// Variables globales

const unsigned num_items = 60;      // número de items
const unsigned tam_vec   = 4;      // tamaño del buffer

unsigned buffer[tam_vec];                 // buffer intermedio

unsigned cont_prod[num_items] = {0};      // verificación: veces producido
unsigned cont_cons[num_items] = {0};      // verificación: veces consumido
unsigned siguiente_dato       = 0;        // próximo dato a producir

unsigned primera_libre=0;
//Inicializamos semáforos
Semaphore libres(tam_vec), ocupadas(0);
Semaphore ex_mutua(1); //Semaforo a 1 puesto q primero esperamos a ocupadas(o a producir), y justo despues accedemos a las variables globales

//**********************************************************************
// funciones comunes a las dos soluciones (fifo y lifo)
//----------------------------------------------------------------------

unsigned producir_dato()
{
   this_thread::sleep_for( chrono::milliseconds( aleatorio<20,100>() ));
   const unsigned dato_producido = siguiente_dato ;
   siguiente_dato++ ;
   cont_prod[dato_producido] ++ ;
   cout << "producido: " << dato_producido << endl << flush ;
   return dato_producido ;
}
//----------------------------------------------------------------------

void consumir_dato( unsigned dato )
{
   assert( dato < num_items );
   cont_cons[dato] ++ ;
   this_thread::sleep_for( chrono::milliseconds( aleatorio<20,100>() ));

   cout << "                  consumido: " << dato << endl ;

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

void  funcion_hebra_productora(  )
{
   for( unsigned i = 0 ; i < num_items ; i++ )
   {
      unsigned dato = producir_dato() ;
      sem_wait(libres);                    // espera hasta tener 1 hueco y lo reserva
      cout << "ENTRANDO EN EX MUTUA PRODUCTOR" << endl;
      sem_wait(ex_mutua);		   // Aseguramos que solo 1 hebra modifica las var globales
      buffer[primera_libre] = dato;        // insertar dato
      primera_libre++;			   // avanzar índice 
      sem_signal(ex_mutua);		   // Una vez hemos modificado var globales, liberamos
      cout << "SALIENDO EX MUTUA PRODUCTOR" << endl;
      sem_signal(ocupadas);                // anunciar que hay 1 ítem disponible
   }
}

//----------------------------------------------------------------------

void funcion_hebra_consumidora(  )
{
   for( unsigned i = 0 ; i < num_items ; i++ )
   {
      sem_wait(ocupadas);		//esperamos hasta tener al menos 1 posición ocupada de la cual leer
      cout << "ENTRANDO EN EX MUTUA CONSUMIDOR" << endl;
      sem_wait(ex_mutua);		   // Aseguramos que solo 1 hebra modifica las var globales
      primera_libre--;   		//actualizamos indice
      unsigned dato=buffer[primera_libre]; //extreamos dato
      sem_signal(ex_mutua);		   // Una vez hemos modificado var globales, liberamos
      cout << "SALIENDO EX MUTUA CONSUMIDOR" << endl;
      sem_signal(libres);		//liberamos el semáforo
      consumir_dato( dato );		//consumimos el dato
    }
}
//----------------------------------------------------------------------

int main()
{
   cout << "-----------------------------------------------------------------" << endl
        << "Problema de los productores-consumidores (solución LIFO )." << endl
        << "------------------------------------------------------------------" << endl
        << flush ;
   thread hebra_productora ( funcion_hebra_productora ),
          hebra_consumidora( funcion_hebra_consumidora );

   hebra_productora.join() ;
   hebra_consumidora.join() ;

   test_contadores();
}
