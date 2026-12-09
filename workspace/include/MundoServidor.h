#if !defined(AFX_MUNDOSERVIDOR_H__INCLUDED_)
#define AFX_MUNDOSERVIDOR_H__INCLUDED_

#include <vector>
#include <pthread.h>
#include "Plano.h"
#include "Esfera.h"
#include "Raqueta.h"
#include "DatosMemCompartida.h"

class CMundo  
{
public:
	void Init();
	CMundo();
	virtual ~CMundo();	
	
	void InitGL();	
	void OnKeyboardDown(unsigned char key, int x, int y);
	void OnTimer(int value);
	void OnDraw();	

	// Métodos para el hilo de recepción de teclas
	void RecibeComandosJugador();
	static void* hilo_comandos(void* d);

	Esfera esfera;
	std::vector<Plano> paredes;
	Plano fondo_izq;
	Plano fondo_dcho;
	Raqueta jugador1;
	Raqueta jugador2;

	int puntos1;
	int puntos2;

	// Tres descriptores distintos (logger, envío al cliente, lectura de teclas)
	int fd_FIFO;
	int fd_FIFO_cliente;
	int fd_FIFO_teclas;
	char cad[200];
	pthread_t thid1;
};

#endif
