#include <iostream>
#include <cassert>
#include <thread>
#include <mutex>
#include <random> // dispositivos, generadores y distribuciones aleatorias
#include <chrono> // duraciones (duration), unidades de tiempo
#include "scd.h"

using namespace std ;
using namespace scd ;

// numero de fumadores 

const int num_fumadores = 3 ;
Semaphore ingr_disp[num_fumadores]={0,0,0};	//Declaramos el array de semáforos (0,1,2)-> valdra 1 si el elemento i esta disponible, 0 sino
Semaphore mostr_vacio(1);
//g++ -std=c++11 -pthread -I. -o ejecutable_exe f1.cpp scd.cpp
//-------------------------------------------------------------------------
// Función que simula la acción de producir un ingrediente, como un retardo
// aleatorio de la hebra (devuelve número de ingrediente producido)

int producir_ingrediente()
{
   // calcular milisegundos aleatorios de duración de la acción de fumar)
   chrono::milliseconds duracion_produ( aleatorio<10,100>() );

   // informa de que comienza a producir
   cout << "Estanquero : empieza a producir ingrediente (" << duracion_produ.count() << " milisegundos)                 " << endl;

   // espera bloqueada un tiempo igual a ''duracion_produ' milisegundos
   this_thread::sleep_for( duracion_produ );

   const int num_ingrediente = aleatorio<0,num_fumadores-1>() ;

   // informa de que ha terminado de producir
   cout << "Estanquero : termina de producir ingrediente " << num_ingrediente << "                 " <<endl;

   return num_ingrediente ;
}

//----------------------------------------------------------------------
// función que ejecuta la hebra del estanquero

void funcion_hebra_estanquero(  )
{
	int i;
	while (true){
		i=producir_ingrediente();
		sem_wait(mostr_vacio); //Esperamos a que el mostrador este vacio
		cout << "Puesto en mostrador el ingrediente: " << i << "                                           ";
		sem_signal(ingr_disp[i]);	//Enviamos una señal al fumador correspondiente
	}
}

//-------------------------------------------------------------------------
// Función que simula la acción de fumar, como un retardo aleatoria de la hebra

void fumar( int num_fumador )
{

   // calcular milisegundos aleatorios de duración de la acción de fumar)
   chrono::milliseconds duracion_fumar( aleatorio<20,200>() );

   // informa de que comienza a fumar

    cout << "Fumador " << num_fumador << "  :"
          << " empieza a fumar (" << duracion_fumar.count() << " milisegundos)" << "                 "<< endl;

   // espera bloqueada un tiempo igual a ''duracion_fumar' milisegundos
   this_thread::sleep_for( duracion_fumar );

   // informa de que ha terminado de fumar

    cout << "Fumador " << num_fumador << "  : termina de fumar, comienza espera de ingrediente." <<"                 "<<endl;

}

//----------------------------------------------------------------------
// función que ejecuta la hebra del fumador
void  funcion_hebra_fumador( int num_fumador )
{
   while( true )
   {
	sem_wait(ingr_disp[num_fumador]);
	cout << "El fumador: " << num_fumador << " ha consumido su ingrediente                                       ";
	sem_signal(mostr_vacio);
	fumar(num_fumador); 
   }
}

//----------------------------------------------------------------------

int main()
{
   //Declaramos las hebras
   thread hebra_estanquero(funcion_hebra_estanquero);
   thread fumadores[3];	//Declaramos array de hebras
   
   for(int i=0;i<3;i++){	//Iniciamos procesos
   	fumadores[i]= thread(funcion_hebra_fumador,i);
   }
   
   //Esperamos a que termine todas
   for(int i=0;i<3;i++){	
   	fumadores[i].join();
   }
   
   hebra_estanquero.join();
   
   
   
}
