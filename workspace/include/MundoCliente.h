#if !defined(AFX_MUNDOCLIENTE_H__INCLUDED_)
#define AFX_MUNDOCLIENTE_H__INCLUDED_

#include <vector>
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
	
	void InitGL();	
	void OnKeyboardDown(unsigned char key, int x, int y);
	void OnTimer(int value);
	void OnDraw();	
	bool activar_bot;

	Esfera esfera;
	std::vector<Plano> paredes;
	Plano fondo_izq;
	Plano fondo_dcho;
	Raqueta jugador1;
	Raqueta jugador2;

	int puntos1;
	int puntos2;
        
        Socket conexion;
        
	//int fd_FIFO_cliente;
	//int fd_FIFO_teclas; 
	int fd_mmap;
	DatosMemCompartida *p_datos_bot;
	char cad[200];
};

#endif
