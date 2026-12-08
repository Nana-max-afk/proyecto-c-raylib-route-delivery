#include "Grafo.h"
#include <algorithm>
#include <set>

int Grafo::agregarNodo(const std::string& nombre, const std::string& descripcion, Vector2 posicion, Color color) {
    int nuevoId = static_cast<int>(m_nodos.size());
    m_nodos.push_back({nuevoId, nombre, descripcion, posicion, color});
    m_listaAdyacencia.emplace_back(); // Inicializar lista de adyacencia para el nuevo nodo
    return nuevoId;
}

void Grafo::agregarArista(int u, int v, float peso, const std::string& nombreVia) {
    if (u < 0 || u >= cantidadNodos() || v < 0 || v >= cantidadNodos()) {
        return; // Protección de límites
    }

    // Grafo no dirigido: se agrega en ambos sentidos
    m_listaAdyacencia[u].push_back({v, peso, nombreVia});
    m_listaAdyacencia[v].push_back({u, peso, nombreVia});
}

RutaDetallada Grafo::calcularRutaDijkstra(int origen, int destino) const {
    RutaDetallada resultado;
    resultado.origen = origen;
    resultado.destino = destino;
    resultado.existeRuta = false;

    int n = cantidadNodos();
    if (origen < 0 || origen >= n || destino < 0 || destino >= n) {
        return resultado;
    }

    // Caso trivial: Origen es el mismo Destino
    if (origen == destino) {
        resultado.existeRuta = true;
        resultado.distanciaTotal = 0.0f;
        resultado.secuenciaNodos = {origen};
        return resultado;
    }

    const float INF = std::numeric_limits<float>::infinity();
    std::vector<float> distancias(n, INF);
    std::vector<int> predecesores(n, -1);
    std::vector<std::string> viaUtilizada(n, "");
    std::vector<float> pesoTramo(n, 0.0f);

    // Min-Priority Queue: almacena pares (distancia_acumulada, id_nodo)
    using ElementoCola = std::pair<float, int>;
    std::priority_queue<ElementoCola, std::vector<ElementoCola>, std::greater<ElementoCola>> pq;

    // Inicialización del nodo origen
    distancias[origen] = 0.0f;
    pq.push({0.0f, origen});

    while (!pq.empty()) {
        auto [distActual, u] = pq.top();
        pq.pop();

        // Si ya encontramos una distancia menor registrada para este nodo, descartar
        if (distActual > distancias[u]) {
            continue;
        }

        // Registrar este nodo en la traza visual de exploración
        PasoExploracion pasoExp;
        pasoExp.nodoActual = u;
        pasoExp.distanciaAcumulada = distActual;

        // Si alcanzamos el destino objetivo, podemos optimizar y detener la búsqueda
        if (u == destino) {
            resultado.exploracion.push_back(std::move(pasoExp));
            break;
        }

        // Relajación de aristas adyacentes
        for (const auto& arista : m_listaAdyacencia[u]) {
            int v = arista.destino;
            float peso = arista.peso;
            bool mejoro = false;

            if (distancias[u] + peso < distancias[v]) {
                distancias[v] = distancias[u] + peso;
                predecesores[v] = u;
                viaUtilizada[v] = arista.nombreVia;
                pesoTramo[v] = peso;
                pq.push({distancias[v], v});
                mejoro = true;
            }
            pasoExp.aristasVistas.emplace_back(v, mejoro);
        }

        resultado.exploracion.push_back(std::move(pasoExp));
    }

    // Si la distancia al destino sigue siendo infinita, no hay camino posible
    if (distancias[destino] == INF) {
        return resultado;
    }

    // Reconstrucción del camino óptimo desde el destino hacia el origen
    std::vector<int> caminoInverso;
    int nodoActual = destino;
    while (nodoActual != -1) {
        caminoInverso.push_back(nodoActual);
        nodoActual = predecesores[nodoActual];
    }

    // Invertir para obtener el orden natural desde el Origen hasta el Destino
    resultado.secuenciaNodos.assign(caminoInverso.rbegin(), caminoInverso.rend());
    resultado.distanciaTotal = distancias[destino];
    resultado.existeRuta = true;

    // Construcción del desglose detallado paso a paso
    float acum = 0.0f;
    for (size_t i = 0; i + 1 < resultado.secuenciaNodos.size(); ++i) {
        int u = resultado.secuenciaNodos[i];
        int v = resultado.secuenciaNodos[i + 1];

        // Buscar información de la vía
        std::string via = viaUtilizada[v];
        float peso = pesoTramo[v];
        acum += peso;

        resultado.pasos.push_back({
            u,
            v,
            m_nodos[u].nombre,
            m_nodos[v].nombre,
            via,
            peso,
            acum
        });
    }

    return resultado;
}

std::vector<std::tuple<int, int, float, std::string>> Grafo::obtenerAristasUnicas() const {
    std::vector<std::tuple<int, int, float, std::string>> aristasUnicas;
    int n = cantidadNodos();

    for (int u = 0; u < n; ++u) {
        for (const auto& arista : m_listaAdyacencia[u]) {
            int v = arista.destino;
            // Para evitar duplicar en el renderizado, solo consideramos u < v
            if (u < v) {
                aristasUnicas.emplace_back(u, v, arista.peso, arista.nombreVia);
            }
        }
    }

    return aristasUnicas;
}
