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

RutaDetallada Grafo::calcularRutaDijkstraConBloqueos(
    int origen,
    int destino,
    const std::vector<bool>& nodosBloqueados,
    const std::vector<std::pair<int, int>>& aristasBloqueadas
) const {
    RutaDetallada resultado;
    resultado.origen = origen;
    resultado.destino = destino;
    resultado.existeRuta = false;

    int n = cantidadNodos();
    if (origen < 0 || origen >= n || destino < 0 || destino >= n) {
        return resultado;
    }
    if (nodosBloqueados[origen] || nodosBloqueados[destino]) {
        return resultado;
    }
    if (origen == destino) {
        resultado.existeRuta = true;
        resultado.distanciaTotal = 0.0f;
        resultado.secuenciaNodos = {origen};
        return resultado;
    }

    auto aristaEstaBloqueada = [&](int u, int v) {
        for (const auto& [bu, bv] : aristasBloqueadas) {
            if ((bu == u && bv == v) || (bu == v && bv == u)) {
                return true;
            }
        }
        return false;
    };

    const float INF = std::numeric_limits<float>::infinity();
    std::vector<float> distancias(n, INF);
    std::vector<int> predecesores(n, -1);

    using ElementoCola = std::pair<float, int>;
    std::priority_queue<ElementoCola, std::vector<ElementoCola>, std::greater<ElementoCola>> pq;

    distancias[origen] = 0.0f;
    pq.push({0.0f, origen});

    while (!pq.empty()) {
        auto [distActual, u] = pq.top();
        pq.pop();

        if (distActual > distancias[u]) continue;
        if (u == destino) break;

        for (const auto& arista : m_listaAdyacencia[u]) {
            int v = arista.destino;
            if (nodosBloqueados[v] || aristaEstaBloqueada(u, v)) {
                continue;
            }
            if (distancias[u] + arista.peso < distancias[v]) {
                distancias[v] = distancias[u] + arista.peso;
                predecesores[v] = u;
                pq.push({distancias[v], v});
            }
        }
    }

    if (distancias[destino] == INF) {
        return resultado;
    }

    std::vector<int> caminoInverso;
    for (int curr = destino; curr != -1; curr = predecesores[curr]) {
        caminoInverso.push_back(curr);
    }
    std::vector<int> secuencia(caminoInverso.rbegin(), caminoInverso.rend());
    return construirRutaDesdeNodos(secuencia);
}

RutaDetallada Grafo::construirRutaDesdeNodos(const std::vector<int>& secuenciaNodos) const {
    RutaDetallada ruta;
    if (secuenciaNodos.empty()) {
        return ruta;
    }

    ruta.existeRuta = true;
    ruta.origen = secuenciaNodos.front();
    ruta.destino = secuenciaNodos.back();
    ruta.secuenciaNodos = secuenciaNodos;
    ruta.distanciaTotal = 0.0f;

    for (size_t i = 0; i + 1 < secuenciaNodos.size(); ++i) {
        int u = secuenciaNodos[i];
        int v = secuenciaNodos[i + 1];

        // Buscar la arista de menor peso entre u y v
        float mejorPeso = std::numeric_limits<float>::infinity();
        std::string mejorVia;
        for (const auto& arista : m_listaAdyacencia[u]) {
            if (arista.destino == v && arista.peso < mejorPeso) {
                mejorPeso = arista.peso;
                mejorVia = arista.nombreVia;
            }
        }

        if (mejorPeso == std::numeric_limits<float>::infinity()) {
            ruta.existeRuta = false;
            return ruta;
        }

        ruta.distanciaTotal += mejorPeso;
        ruta.pasos.push_back({
            u, v, m_nodos[u].nombre, m_nodos[v].nombre, mejorVia, mejorPeso, ruta.distanciaTotal
        });
    }

    return ruta;
}

std::vector<RutaDetallada> Grafo::calcularRutasAlternativas(int origen, int destino, int maxRutas) const {
    std::vector<RutaDetallada> rutasAceptadas;
    if (maxRutas <= 0) {
        return rutasAceptadas;
    }

    // 1. Calcular la mejor ruta (óptima) con Dijkstra completo incluyendo la traza de exploración
    RutaDetallada rutaOptima = calcularRutaDijkstra(origen, destino);
    if (!rutaOptima.existeRuta) {
        return rutasAceptadas;
    }
    rutasAceptadas.push_back(rutaOptima);

    if (maxRutas == 1 || rutaOptima.secuenciaNodos.size() < 2) {
        return rutasAceptadas;
    }

    // 2. Algoritmo de Yen para encontrar hasta (maxRutas - 1) rutas alternativas sin ciclos
    int n = cantidadNodos();
    std::vector<RutaDetallada> candidatas;

    auto existeSecuencia = [](const std::vector<RutaDetallada>& lista, const std::vector<int>& sec) {
        for (const auto& r : lista) {
            if (r.secuenciaNodos == sec) return true;
        }
        return false;
    };

    for (int k = 1; k < maxRutas; ++k) {
        const auto& rutaBase = rutasAceptadas[k - 1].secuenciaNodos;

        for (size_t i = 0; i + 1 < rutaBase.size(); ++i) {
            int nodoDesvio = rutaBase[i];
            std::vector<int> raiz(rutaBase.begin(), rutaBase.begin() + static_cast<ptrdiff_t>(i + 1));

            std::vector<bool> nodosBloqueados(n, false);
            std::vector<std::pair<int, int>> aristasBloqueadas;

            // Bloquear aristas que ya fueron usadas desde la misma raíz en rutas aceptadas previas
            for (const auto& r : rutasAceptadas) {
                if (r.secuenciaNodos.size() > i + 1 &&
                    std::equal(raiz.begin(), raiz.end(), r.secuenciaNodos.begin())) {
                    aristasBloqueadas.emplace_back(r.secuenciaNodos[i], r.secuenciaNodos[i + 1]);
                }
            }

            // Bloquear los nodos anteriores de la raíz para evitar ciclos
            for (size_t j = 0; j < i; ++j) {
                nodosBloqueados[raiz[j]] = true;
            }

            RutaDetallada tramoDesvio = calcularRutaDijkstraConBloqueos(
                nodoDesvio, destino, nodosBloqueados, aristasBloqueadas
            );

            if (tramoDesvio.existeRuta && tramoDesvio.secuenciaNodos.size() >= 2) {
                std::vector<int> secuenciaCompleta = raiz;
                secuenciaCompleta.insert(
                    secuenciaCompleta.end(),
                    tramoDesvio.secuenciaNodos.begin() + 1,
                    tramoDesvio.secuenciaNodos.end()
                );

                if (!existeSecuencia(rutasAceptadas, secuenciaCompleta) &&
                    !existeSecuencia(candidatas, secuenciaCompleta)) {
                    RutaDetallada candidata = construirRutaDesdeNodos(secuenciaCompleta);
                    if (candidata.existeRuta) {
                        candidatas.push_back(std::move(candidata));
                    }
                }
            }
        }

        if (candidatas.empty()) {
            break;
        }

        // Elegir la ruta candidata más corta
        auto mejorIt = std::min_element(
            candidatas.begin(),
            candidatas.end(),
            [](const RutaDetallada& a, const RutaDetallada& b) {
                return a.distanciaTotal < b.distanciaTotal;
            }
        );

        rutasAceptadas.push_back(std::move(*mejorIt));
        candidatas.erase(mejorIt);
    }

    return rutasAceptadas;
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
