#pragma once

#include <vector>
#include <string>
#include <queue>
#include <limits>
#include <tuple>
#include <raylib.h>

/**
 * @brief Estructura que representa una conexión dirigida desde un nodo hacia otro.
 * En un grafo no dirigido, cada camino bidireccional se modela como dos aristas opuestas.
 */
struct Arista {
    int destino;            // Índice o ID del nodo destino
    float peso;             // Distancia en kilómetros o costo de traslado
    std::string nombreVia;  // Nombre de la calle, avenida o vía de conexión
};

/**
 * @brief Estructura que representa un punto de entrega o ubicación en el mapa urbano.
 */
struct Nodo {
    int id;                 // Identificador único numérico (0, 1, 2, ...)
    std::string nombre;     // Nombre de la zona o punto clave
    std::string descripcion;// Detalle comercial o logístico
    Vector2 posicion;       // Coordenadas (X, Y) para el renderizado en la ventana gráfica
    Color color;            // Color distintivo para la interfaz
};

/**
 * @brief Describe un segmento individual dentro del itinerario óptimo encontrado.
 */
struct PasoRuta {
    int idOrigen;
    int idDestino;
    std::string nombreOrigen;
    std::string nombreDestino;
    std::string nombreVia;
    float distanciaTramo;
    float distanciaAcumulada;
};

/**
 * @brief Registra un paso de la exploración de Dijkstra para visualizar cómo el algoritmo
 * evalúa nodos y aristas antes de elegir la ruta óptima.
 */
struct PasoExploracion {
    int nodoActual;                                  // Nodo extraído de la cola de prioridad
    float distanciaAcumulada;                        // Distancia mínima confirmada hasta nodoActual
    std::vector<std::pair<int, bool>> aristasVistas; // Pares (nodoVecino, mejoroDistancia)
};

/**
 * @brief Resultado completo del cálculo de ruta mínima entre un origen y un destino.
 */
struct RutaDetallada {
    bool existeRuta = false;
    int origen = 0;
    int destino = 0;
    float distanciaTotal = 0.0f;
    std::vector<int> secuenciaNodos;          // Secuencia de IDs de nodos: [0, 2, 3...]
    std::vector<PasoRuta> pasos;              // Desglose paso a paso de cada tramo
    std::vector<PasoExploracion> exploracion; // Trazado de evaluación de Dijkstra

    /**
     * @brief Verifica si una arista no dirigida (u, v) forma parte de la ruta óptima.
     */
    bool contieneSegmento(int u, int v) const {
        if (secuenciaNodos.size() < 2) return false;
        for (size_t i = 0; i + 1 < secuenciaNodos.size(); ++i) {
            int a = secuenciaNodos[i];
            int b = secuenciaNodos[i + 1];
            if ((a == u && b == v) || (a == v && b == u)) {
                return true;
            }
        }
        return false;
    }
};

/**
 * @brief Representa un grafo ponderado no dirigido mediante listas de adyacencia.
 */
class Grafo {
private:
    std::vector<Nodo> m_nodos;
    // Lista de adyacencia: para cada nodo i, lista de aristas que parten de i
    std::vector<std::vector<Arista>> m_listaAdyacencia;

public:
    Grafo() = default;

    /**
     * @brief Registra un nuevo nodo en el grafo.
     * @return ID asignado al nodo recién creado.
     */
    int agregarNodo(const std::string& nombre, const std::string& descripcion, Vector2 posicion, Color color);

    /**
     * @brief Agrega una conexión bidireccional (no dirigida) entre dos nodos existentes.
     * @param u Nodo extremo A.
     * @param v Nodo extremo B.
     * @param peso Distancia o costo de traslado.
     * @param nombreVia Nombre de la calle o avenida que conecta ambos nodos.
     */
    void agregarArista(int u, int v, float peso, const std::string& nombreVia);

    /**
     * @brief Ejecuta el algoritmo de Dijkstra con cola de prioridad para encontrar
     * la ruta de menor costo desde un nodo de origen hasta un destino específico.
     * @param origen ID del nodo de partida.
     * @param destino ID del nodo al cual se desea entregar el pedido.
     * @return RutaDetallada con la distancia total y el desglose paso a paso.
     */
    RutaDetallada calcularRutaDijkstra(int origen, int destino) const;

    /**
     * @brief Calcula la mejor ruta y hasta (maxRutas - 1) rutas alternativas simples (sin ciclos)
     * ordenadas por distancia total creciente mediante el algoritmo de Yen + Dijkstra.
     * @param origen ID del nodo de partida.
     * @param destino ID del nodo destino.
     * @param maxRutas Cantidad máxima de rutas a retornar (por defecto 3: óptima + 2 alternativas).
     * @return Vector de rutas ordenadas de la más rápida a las alternativas.
     */
    std::vector<RutaDetallada> calcularRutasAlternativas(int origen, int destino, int maxRutas = 3) const;

private:
    RutaDetallada calcularRutaDijkstraConBloqueos(
        int origen,
        int destino,
        const std::vector<bool>& nodosBloqueados,
        const std::vector<std::pair<int, int>>& aristasBloqueadas
    ) const;

    RutaDetallada construirRutaDesdeNodos(const std::vector<int>& secuenciaNodos) const;

public:

    // Métodos de consulta (getters)
    const std::vector<Nodo>& obtenerNodos() const { return m_nodos; }
    const std::vector<std::vector<Arista>>& obtenerListaAdyacencia() const { return m_listaAdyacencia; }
    const Nodo& obtenerNodo(int id) const { return m_nodos.at(id); }
    int cantidadNodos() const { return static_cast<int>(m_nodos.size()); }

    /**
     * @brief Devuelve la lista de aristas únicas (u < v) para facilitar el renderizado
     * sin dibujar dos veces la misma conexión no dirigida.
     * @return Tupla: {origen, destino, peso, nombreVia}
     */
    std::vector<std::tuple<int, int, float, std::string>> obtenerAristasUnicas() const;
};
