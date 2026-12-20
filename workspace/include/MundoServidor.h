#if !defined(AFX_MUNDOSERVIDOR_H__INCLUDED_)
#define AFX_MUNDOSERVIDOR_H__INCLUDED_

#include <vector>
#include <string>
#include <pthread.h>
#include "Plano.h"
#include "Esfera.h"
#include "Raqueta.h"
#include "DatosMemCompartida.h"
#include"Socket.h"


class CMundo  
{
public:
	void Init();
	CMundo();
	virtual ~CMundo();	
	struct InfoHilo {
            CMundo* mundo;
            int indice;
        };
	void InitGL();	
	void OnKeyboardDown(unsigned char key, int x, int y);
	void OnTimer(int value);
	void OnDraw();	

	// Métodos para el hilo de recepción de teclas
	Socket servidor;
        std::vector<Socket> conexiones;
        std::vector<std::string> nombres;
        pthread_t th_conexiones;

        void GestionaConexiones();
        void RecibeComandosJugador(int indice);
        static void* hilo_conexiones(void* d);
        static void* hilo_comandos(void* d);

	Esfera esfera;
	std::vector<Plano> paredes;
	Plano fondo_izq;
	Plano fondo_dcho;
	Raqueta jugador1;
	Raqueta jugador2;

	int puntos1;
	int puntos2;
	//Socket servidor;
        //Socket conexion;

	//fifo de logger
	int fd_FIFO;
	char cad[200];
//	pthread_t thid1;
};

#endif
