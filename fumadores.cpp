#include <iostream>
#include <cassert>
#include <thread>
#include <mutex>
#include <random> // dispositivos, generadores y distribuciones aleatorias
#include <chrono> // duraciones (duration), unidades de tiempo
#include "scd.h"
//g++ -std=c++11 -pthread -I. -o ejecutable_exe f1.cpp scd.cpp
using namespace std ;
using namespace scd ;

const int num_fumadores = 3 ;
const int num_ingredientes=3;
//-------------------------------------------------------------------------
// Función que simula la acción de producir un ingrediente, como un retardo
// aleatorio de la hebra (devuelve número de ingrediente producido)

int producir_ingrediente()
{
   // calcular milisegundos aleatorios de duración de la acción de fumar)
   chrono::milliseconds duracion_produ( aleatorio<10,100>() );

   // informa de que comienza a producir
   //cout << "Estanquero : empieza a producir ingrediente (" << duracion_produ.count() << " milisegundos)                 " << endl;

   // espera bloqueada un tiempo igual a ''duracion_produ' milisegundos
   this_thread::sleep_for( duracion_produ );

   const int num_ingrediente = aleatorio<0,num_ingredientes-1>() ;

   // informa de que ha terminado de producir
   //cout << "Estanquero : termina de producir ingrediente " << num_ingrediente << "                 " <<endl;

   return num_ingrediente ;
} 

//----------------------------------------------------------------------
// Función que simula la acción de fumar, como un retardo aleatoria de la hebra

void fumar( int num_fumador )
{

   // calcular milisegundos aleatorios de duración de la acción de fumar)
   chrono::milliseconds duracion_fumar( aleatorio<20,200>() );

   // informa de que comienza a fumar

   // cout << "Fumador " << num_fumador << "  :"
   //       << " empieza a fumar (" << duracion_fumar.count() << " milisegundos)" << "                 "<< endl;

   // espera bloqueada un tiempo igual a ''duracion_fumar' milisegundos
   this_thread::sleep_for( duracion_fumar );

   // informa de que ha terminado de fumar

    //cout << "Fumador " << num_fumador << "  : termina de fumar, comienza espera de ingrediente." <<"                 "<<endl;

}
//----------------------------------------------------------------------
//-------------------        MONITOR      ------------------------------
//----------------------------------------------------------------------
class Estanco : public HoareMonitor{
	private:
	int ingr_mostrador;		//Ingrediente actual producido
	CondVar mostrador;		//Espera del mostrador
	CondVar fumadores[num_fumadores]; //MODIFICACIÓN, ahora cada fumador tiene su cola, la cual tendra o ningún proceso o como mucho 1 esperando
	
	
	public:
	Estanco();
	void esperarRecogidaIngrediente();
	void ponerIngrediente(int i);
	void obtenerIngrediente(int num_fumador);
	
};

Estanco::Estanco(){
	ingr_mostrador=-1; //La usamos para gestionar si el mostrador esta  o vacio
	mostrador= newCondVar();
	for (int i=0; i<num_fumadores; ++i) {    
    		fumadores[i] = newCondVar();
    	}

}

//PROCEDIMIENTOS
void Estanco::esperarRecogidaIngrediente(){
	//cout << "Ejecutando esperarIngrediente " << endl;
	//El if es suficiente pues solo hay 1 estanquero
	if(ingr_mostrador != -1){ 	//Si el mostrador NO esta vacio, esperamos
		mostrador.wait(); //Si el mostrador esta ocupado, esperamos a que lo liberen
	}
	//Ya estamos dentro del mostrador
}

void Estanco::ponerIngrediente(int i){
	//cout << "Ejecutando ponerIngrediente " << endl;
	ingr_mostrador=i; //Ponemos el ingrediente
	cout << "PUESTO EL INGREDIENTE " <<  ingr_mostrador << endl; 
	fumadores[i].signal(); //Avisamoss al fumador correcto
}


void Estanco::obtenerIngrediente(int num_fumador){
	//cout << "Ejecutando obtenerIngrediente " << endl;
	//Esperamos mientras el mostrador este libre o nuestro ingrediente no este
	if(ingr_mostrador != num_fumador){ //El if es condición suficiente (solo hay 1 fumador de cada tipo)
	        cout << "Soy el fumador " << num_fumador << " Y no es mi ingrediente el actual ( " << ingr_mostrador << " )" << endl;
		fumadores[num_fumador].wait();
	}
	//Ya obtiene su ingredsiente
	cout << "Soy el fumador " << num_fumador << " Y estoy consumiendo mi ingrediente ( " << ingr_mostrador <<  " )" << endl;
	ingr_mostrador=-1; //El mostrador vuelve a estar vacio (se ha consumido el ingrediente actual)
	mostrador.signal();
}

//----------------------------------------------------------------------
// función que ejecuta la hebra del fumador
void  funcion_hebra_fumador( MRef<Estanco> monitor ,int num_fumador )
{
   while( true ){
	monitor->obtenerIngrediente( num_fumador);
	//cout << "El fumador: " << num_fumador << " ha consumido su ingrediente                                       ";
	fumar(num_fumador); 
   }
}

//----------------------------------------------------------------------
// función que ejecuta la hebra del estanquero

void funcion_hebra_estanquero( MRef<Estanco> monitor)
{
	int i;
	while (true){
		i=producir_ingrediente();
		monitor->ponerIngrediente(i);
		//cout << "Puesto en mostrador el ingrediente: " << i << "                                           ";
		monitor->esperarRecogidaIngrediente();
	}
}

//-------------------------------------------------------------------------
int main(){

   // crear monitor  ('monitor' es una referencia al mismo, de tipo MRef<...>)
   MRef<Estanco> monitor = Create<Estanco>() ;
   
   //Declaramos las hebras
   thread hebra_estanquero(funcion_hebra_estanquero,monitor);
   thread fumadores[num_fumadores];	//Declaramos array de hebras
   
   
   
   for(int i=0;i<num_fumadores;i++){	//Iniciamos procesos
   	fumadores[i]= thread(funcion_hebra_fumador,monitor,i);
   }
   
   //Esperamos a que termine todas
   for(int i=0;i<num_fumadores;i++){	
   	fumadores[i].join();
   }
   
   hebra_estanquero.join();
   
   
   
}
