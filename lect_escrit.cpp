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

const int num_lect=3;
const int num_escrit=5;
class Lec_Esc : public HoareMonitor{
	private:
	int n_lec;
	bool escrib;
	CondVar lectura;
	CondVar escritura;
	
	public:
	Lec_Esc();
	void ini_lectura();
	void fin_lectura();
	void ini_escritura();
	void fin_escritura();
	
};

//Procedimientos
Lec_Esc:: Lec_Esc(){
	n_lec=0;
	escrib=false;
	lectura= newCondVar();
	escritura= newCondVar();
}

void Lec_Esc::ini_lectura(){
	if (escrib){		//Si hay escritor, esperamos
		lectura.wait();
	}
	n_lec++; 		//Registramos un lector más
	cout << "NUMERO LECTORES: " << n_lec << endl;
	lectura.signal();	//Despertamos en cadena (si fuese posible)
}

void Lec_Esc::fin_lectura(){
	n_lec--;		//Decrementamos un lector
	cout << "NUMERO LECTORES " << n_lec << endl;
	if (n_lec == 0){	//Si es el ultimo, despertamos al escritor
		escritura.signal();	
	}
}


void Lec_Esc::ini_escritura(){
				//Si hay lectores u otro escritor, esperamos
	if (n_lec > 0 || escrib){
		escritura.wait();
	}
	escrib=true;		//Estamos escribiendo nosotros ahora
}

void Lec_Esc::fin_escritura(){
	escrib=false;		//Hemos terminado de escribir
	if (!lectura.empty()){	//Si hay lectores pendientes, les liberamos
		lectura.signal();
	}
	else{			//Sino, despertamos a otro escritor
		escritura.signal();
	}
}

//Funciones de las hebras
void leer(int i){
	   chrono::milliseconds duracion_lect( aleatorio<100,400>() );
	   cout << "Soy el LECTOR: " << i << endl;
	   cout << "Iniciando LECTURA..." << "(" << duracion_lect.count() << " ms)" << endl;
	   this_thread::sleep_for( duracion_lect );
	   cout << "Fin de LECTURA" << endl;
}

void escribir(int i){
	   chrono::milliseconds duracion_escrt( aleatorio<100,400>() );
	   cout << "------------------------------------------------------------" << endl;
	   cout << "Soy el ESCRITOR: " << i << endl;
	   cout << "Iniciando ESCRITURA..." << "(" << duracion_escrt.count() << " ms)" << endl;
	   this_thread::sleep_for( duracion_escrt );
	   cout << "Fin de ESCRITURA" << endl;
	   cout << "------------------------------------------------------------" << endl;
}


void  funcion_hebra_lector( MRef<Lec_Esc> monitor, int i){
	while( true ){
		monitor->ini_lectura();
		leer(i);
		monitor->fin_lectura();
		// Espera adicional
      		chrono::milliseconds dur( aleatorio<50,150>() );
      		this_thread::sleep_for(dur);
   	}
}

void funcion_hebra_escritor(MRef<Lec_Esc> monitor, int i){
	while(true){
		monitor->ini_escritura();
		escribir(i);
		monitor->fin_escritura();
		// Espera adicional
      		//chrono::milliseconds dur( aleatorio<50,150>() );
      		//this_thread::sleep_for(dur);
	}
}

int main(){
	// crear monitor  ('monitor' es una referencia al mismo, de tipo MRef<...>)
   	MRef<Lec_Esc> monitor = Create<Lec_Esc>() ;
   	//Declaramos las hebras
   	thread lectores[num_lect];
   	thread escritores[num_escrit];	//Declaramos array de hebras
   
   
   
   	for(int i=0;i<num_lect;i++){	//Iniciamos procesos
   		lectores[i]= thread(funcion_hebra_lector,monitor,i);
   	}
   	
   	for(int i=0;i<num_escrit;i++){	//Iniciamos procesos
   		escritores[i]= thread(funcion_hebra_escritor,monitor,i);
   	}
   
   	//Esperamos a que termine todas
   	for(int i=0;i<num_lect;i++){	
   		lectores[i].join();
   	}
   	
   	for(int i=0;i<num_escrit;i++){	
   		escritores[i].join();
   	}
   
}




