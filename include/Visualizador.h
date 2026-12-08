#pragma once

#include "Grafo.h"
#include <raylib.h>
#include <string>
#include <vector>

/**
 * @brief Modo de selección en la interfaz para que el cliente elija
 * tanto su ubicación de partida (Origen) como el punto de llegada (Destino).
 */
enum class ModoSeleccion {
    ORIGEN,
    DESTINO
};

/**
 * @brief Clase encargada del renderizado gráfico 2D, interactividad y simulación visual
 * del sistema de rutas de delivery utilizando la librería Raylib.
 */
class Visualizador {
private:
    const Grafo& m_grafo;
    int m_anchoVentana;
    int m_altoVentana;
    std::string m_titulo;

    // Estado de la aplicación
    int m_nodoOrigen;               // Ubicación de partida elegida por el cliente
    int m_nodoDestinoSeleccionado;  // Destino objetivo elegido por el cliente
    ModoSeleccion m_modoSeleccion;  // Indica si el clic/tecla asigna Origen o Destino
    RutaDetallada m_rutaActual;     // Información de la ruta óptima calculada

    // Parámetros de la animación paso a paso de Dijkstra (exploración)
    bool m_explorandoDijkstra;      // True mientras se anima cómo Dijkstra evalúa el grafo
    size_t m_indiceExploracion;     // Paso actual dentro de m_rutaActual.exploracion
    float m_tiempoPasoExploracion;  // Temporizador acumulado para avanzar al siguiente paso
    float m_duracionPaso;           // Duración de cada paso de exploración (segundos)

    // Parámetros de la simulación del cadete de delivery
    float m_progresoCadete;         // De 0.0f (origen) a 1.0f (destino)
    float m_velocidadAnimacion;     // Velocidad de avance de la simulación
    bool m_animacionPausada;
    Vector2 m_posicionCadete;       // Coordenadas actuales del cadete en el mapa

    // Layout de la interfaz
    float m_anchoMapa;              // Ancho del lienzo del grafo
    float m_anchoPanel;             // Ancho de la barra lateral de control

public:
    /**
     * @brief Constructor del visualizador.
     * @param grafo Referencia al grafo cargado con la topología de la ciudad.
     * @param ancho Ancho total de la ventana (ej. 1120 px).
     * @param alto Alto total de la ventana (ej. 720 px).
     * @param titulo Título de la ventana de la aplicación.
     */
    Visualizador(const Grafo& grafo, int ancho = 1120, int alto = 720, const std::string& titulo = "Delivery Route Optimizer - Dijkstra (Raylib)");

    ~Visualizador();

    /**
     * @brief Inicia el ciclo principal de renderizado y eventos de Raylib.
     */
    void ejecutar();

private:
    // Métodos de actualización lógica y eventos
    void procesarEntrada();
    void actualizarLogica(float deltaTime);
    void seleccionarOrigen(int nuevoOrigen);
    void seleccionarDestino(int nuevoDestino);
    void recalcularYAnimarRuta();

    // Métodos de renderizado visual
    void dibujarMapa();
    void dibujarCuadricula();
    void dibujarConexiones();
    void dibujarNodos();
    void dibujarCadete();
    void dibujarPanelLateral();

    // Componentes auxiliares de interfaz (GUI)
    bool dibujarBoton(Rectangle rect, const char* texto, const char* etiquetaEstado, const char* atajo, bool esOrigen, bool esDestino, Color colorAcento);
    bool dibujarBotonModo(Rectangle rect, const char* texto, bool activo, Color colorActivo);
    void dibujarEtiquetaDistancia(Vector2 p1, Vector2 p2, float distancia, const std::string& via, bool enRutaOptima);
    Vector2 calcularPosicionInterpoladaRuta(float progreso) const;
};
