#include <fstream>
#include <iostream>
#include "MundoCliente.h"
#include "glut.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h> 
#include <unistd.h>
#include <sys/mman.h>

using namespace std;

CMundo::CMundo()
{
	Init();
}

CMundo::~CMundo()
{
	conexion.Close();
	if (activar_bot) {
		munmap(p_datos_bot, sizeof(DatosMemCompartida));
	}
}

void CMundo::InitGL()
{
	glEnable(GL_LIGHT0);
	glEnable(GL_LIGHTING);
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_COLOR_MATERIAL);
	
	glMatrixMode(GL_PROJECTION);
	gluPerspective(40.0, 800/600.0f, 0.1, 150);
}

void print(char *mensaje, int x, int y, float r, float g, float b)
{
	glDisable(GL_LIGHTING);

	glMatrixMode(GL_TEXTURE);
	glPushMatrix();
	glLoadIdentity();

	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	gluOrtho2D(0, glutGet(GLUT_WINDOW_WIDTH), 0, glutGet(GLUT_WINDOW_HEIGHT));

	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glLoadIdentity();

	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_BLEND);
	glColor3f(r,g,b);
	glRasterPos3f(x, glutGet(GLUT_WINDOW_HEIGHT)-18-y, 0);
	int len = strlen(mensaje);
	for (int i = 0; i < len; i++) 
		glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, mensaje[i]);
		
	glMatrixMode(GL_TEXTURE);
	glPopMatrix();

	glMatrixMode(GL_PROJECTION);
	glPopMatrix();

	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();

	glEnable(GL_DEPTH_TEST);
}

void CMundo::OnDraw()
{
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	glMatrixMode(GL_MODELVIEW);	
	glLoadIdentity();
	
	gluLookAt(0.0, 0, 17,
		0.0, 0.0, 0.0,
		0.0, 1.0, 0.0);

	char cad[100];
	sprintf(cad, "Jugador1: %d", puntos1);
	print(cad, 10, 0, 1, 1, 1);
	sprintf(cad, "Jugador2: %d", puntos2);
	print(cad, 650, 0, 1, 1, 1);

	for(int i = 0; i < paredes.size(); i++)
		paredes[i].Dibuja();

	fondo_izq.Dibuja();
	fondo_dcho.Dibuja();
	jugador1.Dibuja();
	jugador2.Dibuja();
	esfera.Dibuja();

	glutSwapBuffers();
}

void CMundo::OnTimer(int value)
{
	// 1. Leer el estado actual del juego desde el servidor
	conexion.Receive(cad, sizeof(cad));
	sscanf(cad, "%f %f %f %f %f %f %f %f %f %f %f %d %d", 
		&esfera.radio,
		&esfera.centro.x, &esfera.centro.y,
		&jugador1.x1, &jugador1.y1, &jugador1.x2, &jugador1.y2,
		&jugador2.x1, &jugador2.y1, &jugador2.x2, &jugador2.y2, 
		&puntos1, &puntos2);

	// 2. Actualizar memoria compartida para el bot y ejecutar su acción
	if (activar_bot) {
		p_datos_bot->esfera = esfera;
		p_datos_bot->raqueta1 = jugador1;
		switch (p_datos_bot->accion) {
			case 1:
				CMundo::OnKeyboardDown('w', 0, 0);
				break;
			case -1:
				CMundo::OnKeyboardDown('s', 0, 0);
				break;
		}
	}
	// 3. Comprobar fin de partida
	if (puntos1 == 3 || puntos2 == 3)
	{
		p_datos_bot->cerrar = 1;
		exit(0);
	}
}

void CMundo::OnKeyboardDown(unsigned char key, int x, int y)
{
	switch(key)
	{
		case 'a': jugador1.velocidad.x = -1.0f; break;
		case 'd': jugador1.velocidad.x =  1.0f; break;
		case 's':
		case 'S': jugador1.velocidad.y = -4.0f; break;
		case 'w':
		case 'W': jugador1.velocidad.y =  4.0f; break;
		case 'l':
		case 'L': jugador2.velocidad.y = -4.0f; break;
		case 'o':
		case 'O': jugador2.velocidad.y =  4.0f; break;
	}
	// Enviar la tecla pulsada al servidor
	conexion.Send((char*)&key, sizeof(unsigned char));
}

void CMundo::Init()
{
	Plano p;
	// Pared inferior
	p.x1 = -7; p.y1 = -5;
	p.x2 =  7; p.y2 = -5;
	paredes.push_back(p);

	// Pared superior
	p.x1 = -7; p.y1 = 5;
	p.x2 =  7; p.y2 = 5;
	paredes.push_back(p);

	fondo_izq.r = 0;
	fondo_izq.x1 = -7; fondo_izq.y1 = -5;
	fondo_izq.x2 = -7; fondo_izq.y2 =  5;

	fondo_dcho.r = 0;
	fondo_dcho.x1 = 7; fondo_dcho.y1 = -5;
	fondo_dcho.x2 = 7; fondo_dcho.y2 =  5;

	// Jugador 1 (izquierda)
	jugador1.g = 0;
	jugador1.x1 = -6; jugador1.y1 = -1;
	jugador1.x2 = -6; jugador1.y2 =  1;

	// Jugador 2 (derecha)
	jugador2.g = 0;
	jugador2.x1 = 6; jugador2.y1 = -1;
	jugador2.x2 = 6; jugador2.y2 =  1;

	// nombre al usuario
	char nombre[100];
	cout << "Introduce nombre del jugador: ";
	cin >> nombre;

	//Conectar con el servidor 
	char ip[] = "127.0.0.1";
	if (conexion.Connect(ip, 5000) < 0) {
		perror("Error al conectar con el servidor");
	}

	//Enviar nombre al servidor
	conexion.Send(nombre, strlen(nombre) + 1); 

	// Proyección de fichero en memoria para el bot
	char resp;
	cout << "¿Usar bot en este cliente? (s/n): ";
	cin >> resp;
	activar_bot = (resp == 's' || resp == 'S');

	if (activar_bot) {
		// Proyección de fichero en memoria para el bot
		if ((fd_mmap = open("mmap_bot", O_RDWR | O_CREAT | O_TRUNC, 0600)) < 0) {
			perror("No puede abrirse el fichero de proyección de memoria");
		}

		ftruncate(fd_mmap, sizeof(DatosMemCompartida));

		if ((void *)(p_datos_bot = (DatosMemCompartida *)(mmap(NULL, sizeof(DatosMemCompartida), PROT_READ | PROT_WRITE, MAP_SHARED, fd_mmap, 0))) == (void *)MAP_FAILED) {
			perror("Error en la proyección del archivo");
			close(fd_mmap);
		}
		close(fd_mmap);
	}
	close(fd_mmap);
}
