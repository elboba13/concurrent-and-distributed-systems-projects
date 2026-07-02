// -----------------------------------------------------------------------------
// Darío Robles Montoro
// Sistemas concurrentes y Distribuidos.
// Práctica 3. Implementación de algoritmos distribuidos con MPI
//
// Archivo: filosofos-interb.cpp
// Implementación del problema de los filósofos (con camarero).
// Archivo completo
// Compilar: mpicxx -std=c++11 -o filo_ex filo_ex.cpp
// Ejecutar: mpirun -oversubscribe -np 12 ./filo_ex
// -----------------------------------------------------------------------------

//ARREGLAR PROBLEMA INTERBLOQUEO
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
const int etiq_chupito=2;   //Etiqueta para solicitar chupito
const int etiq_beber=3;    //Etiqueta dar (o no) chupito
const int etiq_coct=4;   //Etiqueta para coctelero
//const int etiq_asiento=2; Camarero no gestiona asientos
//const int etiq_levantar=3;

//Identificadores
const int num_proc=12;
const int id_camarero=num_proc -2; //Suponemos que el camarero sigue siendo el 10 y el coctelero el 11
const int id_coct= num_proc -1;
const int
   max_sentados  =4 ,
   num_filosofos = 5 ,              // número de filósofos 
   num_filo_ten  = 2*num_filosofos, // número de filósofos y tenedores 
   num_procesos  = num_filo_ten +2 ,   // número de procesos total (filo + ten + camarero)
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

void funcion_filosofos( int id )
{
  int id_ten_izq = (id+1)              % num_filo_ten, //id. tenedor izq.
      id_ten_der = (id+num_filo_ten-1) % num_filo_ten; //id. tenedor der.
      int knoc=0;
      int permiso=0;
      int chupito=1;
      int beber=2;
      MPI_Status st;
  while ( true )
  {
  
    //solicitar asiento
    cout << "Filósofo se sienta en la mesa" << endl;
    //MPI_Ssend( &permiso,1,MPI_INT, id_camarero, etiq_asiento, MPI_COMM_WORLD);
    
    //COGER TENEDORES
    if(id == filo_drch){
      cout << "FILOSOFO DERECHA" << endl;
       //cout << "Filósofo " << id << " solicita ten. der. " << id_ten_der << endl;
      // solicitar tenedor derecho
      MPI_Ssend( &knoc, 1, MPI_INT, id_ten_der, etiq_peticion, MPI_COMM_WORLD );

      // solicitar tenedor izquierdo (bloquea hasta que el tenedor haga Recv)
      MPI_Ssend( &knoc, 1, MPI_INT, id_ten_izq, etiq_peticion, MPI_COMM_WORLD );
    
      //cout << "Filósofo " << id << " comienza a comer" << endl ;
      sleep_for( milliseconds( aleatorio<10,100>() ) );

      //cout << "Filósofo " << id << " suelta ten. der. " << id_ten_der << endl;
      // soltar el tenedor derecho
      MPI_Ssend( &knoc, 1, MPI_INT, id_ten_der, etiq_liberar, MPI_COMM_WORLD );
    
      //cout << "Filósofo " << id << " suelta ten. izq. " << id_ten_izq << endl;
      // soltar el tenedor izquierdo
      MPI_Ssend( &knoc, 1, MPI_INT, id_ten_izq, etiq_liberar, MPI_COMM_WORLD );
    }
    else{
      // solicitar tenedor izquierdo (bloquea hasta que el tenedor haga Recv)
      //cout << "Filósofo " << id << " solicita ten. izq. " << id_ten_izq << endl;
      MPI_Ssend( &knoc, 1, MPI_INT, id_ten_izq, etiq_peticion, MPI_COMM_WORLD );

      //cout << "Filósofo " << id << " solicita ten. der. " << id_ten_der << endl;
      // solicitar tenedor derecho
      MPI_Ssend( &knoc, 1, MPI_INT, id_ten_der, etiq_peticion, MPI_COMM_WORLD);

      //cout << "Filósofo " << id << " comienza a comer" << endl ;
      sleep_for( milliseconds( aleatorio<10,100>() ) );

      //SOLTAR TENEDORES
      //cout << "Filósofo " << id << " suelta ten. izq. " << id_ten_izq << endl;
      // soltar el tenedor izquierdo
      MPI_Ssend( &knoc, 1, MPI_INT, id_ten_izq, etiq_liberar, MPI_COMM_WORLD );

      //cout << "Filósofo " << id << " suelta ten. der. " << id_ten_der << endl;
      // soltar el tenedor derecho
      MPI_Ssend( &knoc, 1, MPI_INT, id_ten_der, etiq_liberar, MPI_COMM_WORLD );
    }
    //abandonar mesa
    //MPI_Ssend(& knoc, 1, MPI_INT, id_camarero, etiq_levantar,MPI_COMM_WORLD); //No necesitamos al camarero
    //no tenemos q esperar ninguna confirmación para levantarnos
    
    //CHUPITOS
    cout << "**** Filósofo solicita chupito ****" << endl;
    MPI_Ssend(&chupito, 1,MPI_INT, id_camarero,etiq_chupito,MPI_COMM_WORLD);
    MPI_Recv(&beber,1,MPI_INT,id_camarero,etiq_beber, MPI_COMM_WORLD,&st);
    if( beber == 0){
      cout << "++++++++++++++++++++++" << endl;
      cout << "Bebiendo chupito" << endl;
      cout << "++++++++++++++++++++++" << endl;
      sleep_for( milliseconds( aleatorio<10,100>() ) );
    }
    if(beber == 1){
      cout << "----------------------------" << endl;
      cout << "Soy el filósofo: " << id << " y no me han servido mi chupito" << endl;
      cout << "----------------------------" << endl;
    }
    //pensar
    //cout << "Filósofo " << id << " comienza a pensar" << endl;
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
    //cout << "Ten. " << id << " ha sido cogido por filo. " << id_filosofo << endl;

    // 2. Recibir liberación del mismo filósofo
    MPI_Recv( &knoc, 1, MPI_INT,id_filosofo, etiq_liberar,MPI_COMM_WORLD, &estado );

    //cout << "Ten. " << id << " ha sido liberado por filo. " << id_filosofo << endl;

  }
}
// ---------------------------------------------------------------------
void funcion_coctelero(){
    int pet=0;
    int envio=1;
    MPI_Status st;
    while(true){
      MPI_Recv(&pet,1,MPI_INT, id_camarero, etiq_coct, MPI_COMM_WORLD, &st);
      cout << "COCTERLO RELLENANDO" << endl;
      sleep_for( milliseconds( aleatorio<10,100>() ) );
      MPI_Ssend(&envio,1,MPI_INT,id_camarero,etiq_coct,MPI_COMM_WORLD);
    }
}
// ---------------------------------------------------------------------
void funcion_camarero()
{
    //int n_sentados = 0;
    int chupitos=6;
    int pet_anul=0;
    int pet_chupito=2;
    int afir=0;
    int neg=1;
    int llenar=3;
    int llenado=4;
    bool rellenando=false;
    //int knoc = 0;        // valor sin importancia
    MPI_Status st;

    while (true) {
      if(!rellenando){ //Modo normal
        MPI_Recv(&pet_chupito,1,MPI_INT, MPI_ANY_SOURCE, etiq_chupito, MPI_COMM_WORLD, &st); //Esperamos petición de chupito
        int filo_actual=st.MPI_SOURCE;
        cout << "Camarero atiende a filosofo" << endl;
        //Gestionamos el envio de respuesta
        if( chupitos > 0){ //Si quedan chupitos, respuesta afirmativa
           cout << "QUEDAN CHUPITOS(" << chupitos << ")" << endl;
           MPI_Ssend(&afir,1,MPI_INT, filo_actual, etiq_beber,MPI_COMM_WORLD);
           chupitos--;
        }
        else{
           MPI_Ssend(&neg,1,MPI_INT, filo_actual, etiq_beber,MPI_COMM_WORLD);
           pet_anul ++;
           cout << "Total anulados: " << pet_anul << endl;
        }
        
        if(chupitos == 0 && pet_anul==4){ //Cuando no quedan chupitos y hemos rechazado a 4
          cout << "***************************" << endl;
          cout << "LLAMANDO A COCTELERO!" << endl;
          cout << "***************************" << endl;
          MPI_Ssend(&llenar,1,MPI_INT, id_coct, etiq_coct, MPI_COMM_WORLD);
          rellenando=true; //Activamos bloqueo
        }
      }
      else{ //Modo bloqueado (esperamos confirmación)
          MPI_Recv(&llenado,1,MPI_INT,id_coct,etiq_coct, MPI_COMM_WORLD, &st);
          cout << "///////////////////////////////////" << endl;
          cout << "BANDEJA RELLANADA, a beber!!!" << endl;
          cout << "///////////////////////////////////" << endl;
          chupitos = 6;
          rellenando=false;
          pet_anul=0; //Reseteamos contador
      }
    }
        
        
        
    
    
        //El camarero NO gestiona asientos (siempre se sientan)
        /*int etiq_aceptable;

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
        */
    
}

// ---------------------------------------------------------------------

int main( int argc, char** argv )
{
   int id_propio, num_procesos_actual ;

   MPI_Init( &argc, &argv );
   MPI_Comm_rank( MPI_COMM_WORLD, &id_propio );
   MPI_Comm_size( MPI_COMM_WORLD, &num_procesos_actual );


   if (num_procesos == num_procesos_actual) {
    if (id_propio == num_procesos - 2) {
        // último proceso → camarero
        funcion_camarero();
    }
    else if(id_propio == num_procesos_actual -1){
        funcion_coctelero();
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

//Nota: En la ejecucción se descuadran un poco los mensajes y parece que el camarero antiende a los filosofos mientras esta bloqueado, pero aseguramos que no puesto que no se imprime el mensaje "Camarero atiende a filosofo" mientras se rellena
