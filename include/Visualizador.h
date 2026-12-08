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
 * Permite seleccionar cualquier punto libre del mapa (o nodos clave) como origen y destino,
 * mostrando la mejor ruta junto con 2 rutas alternativas.
 */
class Visualizador {
private:
    const Grafo& m_grafoBase;       // Topología base de la ciudad
    Grafo m_grafoActivo;            // Grafo dinámico que incluye puntos libres elegidos en el mapa
    int m_anchoVentana;
    int m_altoVentana;
    std::string m_titulo;

    // Estado de Origen y Destino (pueden ser nodos base o coordenadas libres en el mapa)
    bool m_origenEsLibre;
    Vector2 m_posOrigenLibre;
    int m_nodoOrigenBase;
    int m_idOrigenActivo;

    bool m_destinoEsLibre;
    Vector2 m_posDestinoLibre;
    int m_nodoDestinoBase;
    int m_idDestinoActivo;

    ModoSeleccion m_modoSeleccion;  // Indica si el clic asigna Origen o Destino

    // Rutas calculadas: [0] = Mejor Ruta, [1] = Alternativa 1, [2] = Alternativa 2
    std::vector<RutaDetallada> m_rutas;
    size_t m_rutaSeleccionadaIdx;

    // Parámetros de la animación paso a paso de Dijkstra (exploración)
    bool m_explorandoDijkstra;
    size_t m_indiceExploracion;
    float m_tiempoPasoExploracion;
    float m_duracionPaso;

    // Parámetros de la simulación del cadete de delivery
    float m_progresoCadete;
    float m_velocidadAnimacion;
    bool m_animacionPausada;
    Vector2 m_posicionCadete;

    // Layout de la interfaz
    float m_anchoMapa;
    float m_anchoPanel;

public:
    Visualizador(const Grafo& grafo, int ancho = 1160, int alto = 740, const std::string& titulo = "Delivery App - Mejor Ruta y Alternativas (Raylib)");
    ~Visualizador();

    /**
     * @brief Inicia el ciclo principal de renderizado y eventos de Raylib.
     */
    void ejecutar();

private:
    // Lógica de selección, reconstrucción del grafo y cálculo de rutas
    void procesarEntrada();
    void actualizarLogica(float deltaTime);
    void fijarOrigenNodo(int idBase);
    void fijarOrigenLibre(Vector2 pos);
    void fijarDestinoNodo(int idBase);
    void fijarDestinoLibre(Vector2 pos);
    void reconstruirGrafoYCalcularRutas();
    void conectarPuntoLibreAlGrafo(const std::string& nombre, const std::string& desc, Vector2 pos, Color color, int& outId);

    // Métodos de renderizado visual
    void dibujarMapa();
    void dibujarCuadricula();
    void dibujarConexiones();
    void dibujarNodos();
    void dibujarCadete();
    void dibujarPanelLateral();

    // Componentes auxiliares de interfaz (GUI)
    bool dibujarBotonModo(Rectangle rect, const char* texto, bool activo, Color colorActivo);
    bool dibujarTarjetaRuta(Rectangle rect, size_t indice, const RutaDetallada& ruta, float distOptima, bool seleccionada, Color colorRuta);
    void dibujarEtiquetaDistancia(Vector2 p1, Vector2 p2, float distancia, bool enRutaActiva, Color colorBorde);
    Vector2 calcularPosicionInterpoladaRuta(float progreso) const;
    const RutaDetallada* obtenerRutaActiva() const;
};
