#include "Visualizador.h"
#include <cmath>
#include <cstdio>
#include <algorithm>
#include <unordered_set>

static inline float DistanciaEntrePuntos(Vector2 a, Vector2 b) {
    float dx = b.x - a.x;
    float dy = b.y - a.y;
    return std::sqrt(dx * dx + dy * dy);
}

Visualizador::Visualizador(const Grafo& grafo, int ancho, int alto, const std::string& titulo)
    : m_grafoBase(grafo),
      m_grafoActivo(grafo),
      m_anchoVentana(ancho),
      m_altoVentana(alto),
      m_titulo(titulo),
      m_origenEsLibre(false),
      m_posOrigenLibre{0.0f, 0.0f},
      m_nodoOrigenBase(0),
      m_idOrigenActivo(0),
      m_destinoEsLibre(false),
      m_posDestinoLibre{0.0f, 0.0f},
      m_nodoDestinoBase(3),
      m_idDestinoActivo(3),
      m_modoSeleccion(ModoSeleccion::ORIGEN),
      m_rutaSeleccionadaIdx(0),
      m_explorandoDijkstra(true),
      m_indiceExploracion(0),
      m_tiempoPasoExploracion(0.0f),
      m_duracionPaso(0.28f),
      m_progresoCadete(0.0f),
      m_velocidadAnimacion(0.24f),
      m_animacionPausada(false),
      m_posicionCadete{0.0f, 0.0f},
      m_anchoMapa(740.0f),
      m_anchoPanel(static_cast<float>(ancho) - 740.0f)
{
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(m_anchoVentana, m_altoVentana, m_titulo.c_str());
    SetTargetFPS(60);

    reconstruirGrafoYCalcularRutas();
}

Visualizador::~Visualizador() {
    CloseWindow();
}

void Visualizador::ejecutar() {
    while (!WindowShouldClose()) {
        float deltaTime = GetFrameTime();

        procesarEntrada();
        actualizarLogica(deltaTime);

        BeginDrawing();
        ClearBackground(Color{15, 19, 28, 255});

        dibujarMapa();
        dibujarPanelLateral();

        EndDrawing();
    }
}

const RutaDetallada* Visualizador::obtenerRutaActiva() const {
    if (m_rutas.empty()) {
        return nullptr;
    }
    size_t idx = std::min(m_rutaSeleccionadaIdx, m_rutas.size() - 1);
    return &m_rutas[idx];
}

void Visualizador::conectarPuntoLibreAlGrafo(const std::string& nombre, const std::string& desc, Vector2 pos, Color color, int& outId) {
    // Calcular la distancia en píxeles a todos los nodos base de la ciudad
    const auto& nodosBase = m_grafoBase.obtenerNodos();
    std::vector<std::pair<float, int>> distanciasNodos;
    distanciasNodos.reserve(nodosBase.size());

    for (const auto& n : nodosBase) {
        distanciasNodos.emplace_back(DistanciaEntrePuntos(pos, n.posicion), n.id);
    }

    std::sort(distanciasNodos.begin(), distanciasNodos.end());

    outId = m_grafoActivo.agregarNodo(nombre, desc, pos, color);

    // Conectar el punto libre con las 2 intersecciones más cercanas para dar acceso real a la red vial
    size_t conexiones = std::min<size_t>(2, distanciasNodos.size());
    for (size_t i = 0; i < conexiones; ++i) {
        float distPx = distanciasNodos[i].first;
        int idVecino = distanciasNodos[i].second;
        // Escala aproximada del mapa: ~58 px equivalen a 1.0 km
        float distKm = std::max(0.2f, std::round((distPx / 58.0f) * 10.0f) / 10.0f);
        m_grafoActivo.agregarArista(outId, idVecino, distKm, i == 0 ? "Acceso Local Principal" : "Calle Conectora");
    }
}

void Visualizador::reconstruirGrafoYCalcularRutas() {
    m_grafoActivo = m_grafoBase;

    if (m_origenEsLibre) {
        conectarPuntoLibreAlGrafo("Tu Ubicacion", "Punto de partida seleccionado", m_posOrigenLibre, Color{255, 170, 0, 255}, m_idOrigenActivo);
    } else {
        m_idOrigenActivo = m_nodoOrigenBase;
    }

    if (m_destinoEsLibre) {
        conectarPuntoLibreAlGrafo("Destino Elegido", "Punto de llegada en mapa", m_posDestinoLibre, Color{0, 220, 125, 255}, m_idDestinoActivo);
    } else {
        m_idDestinoActivo = m_nodoDestinoBase;
    }

    // Calcular la mejor ruta y hasta 2 rutas alternativas (3 en total)
    m_rutas = m_grafoActivo.calcularRutasAlternativas(m_idOrigenActivo, m_idDestinoActivo, 3);
    m_rutaSeleccionadaIdx = 0;
    m_progresoCadete = 0.0f;
    m_posicionCadete = calcularPosicionInterpoladaRuta(0.0f);

    // Iniciar fase de exploración paso a paso de Dijkstra
    m_indiceExploracion = 0;
    m_tiempoPasoExploracion = 0.0f;
    m_explorandoDijkstra = (!m_rutas.empty() && !m_rutas[0].exploracion.empty());
}

void Visualizador::fijarOrigenNodo(int idBase) {
    if (idBase < 0 || idBase >= m_grafoBase.cantidadNodos()) return;
    if (!m_destinoEsLibre && idBase == m_nodoDestinoBase) {
        m_nodoDestinoBase = m_origenEsLibre ? ((idBase + 1) % m_grafoBase.cantidadNodos()) : m_nodoOrigenBase;
    }
    m_origenEsLibre = false;
    m_nodoOrigenBase = idBase;
    m_modoSeleccion = ModoSeleccion::DESTINO;
    reconstruirGrafoYCalcularRutas();
}

void Visualizador::fijarOrigenLibre(Vector2 pos) {
    m_origenEsLibre = true;
    m_posOrigenLibre = pos;
    m_modoSeleccion = ModoSeleccion::DESTINO;
    reconstruirGrafoYCalcularRutas();
}

void Visualizador::fijarDestinoNodo(int idBase) {
    if (idBase < 0 || idBase >= m_grafoBase.cantidadNodos()) return;
    if (!m_origenEsLibre && idBase == m_nodoOrigenBase) {
        m_nodoOrigenBase = m_destinoEsLibre ? ((idBase + 1) % m_grafoBase.cantidadNodos()) : m_nodoDestinoBase;
    }
    m_destinoEsLibre = false;
    m_nodoDestinoBase = idBase;
    reconstruirGrafoYCalcularRutas();
}

void Visualizador::fijarDestinoLibre(Vector2 pos) {
    m_destinoEsLibre = true;
    m_posDestinoLibre = pos;
    reconstruirGrafoYCalcularRutas();
}

void Visualizador::procesarEntrada() {
    if (IsKeyPressed(KEY_TAB)) {
        m_modoSeleccion = (m_modoSeleccion == ModoSeleccion::ORIGEN)
                              ? ModoSeleccion::DESTINO
                              : ModoSeleccion::ORIGEN;
    }

    // Atajos numéricos [0..6] para elegir rápidamente nodos base
    int nodoTecla = -1;
    if (IsKeyPressed(KEY_ZERO)  || IsKeyPressed(KEY_KP_0)) nodoTecla = 0;
    if (IsKeyPressed(KEY_ONE)   || IsKeyPressed(KEY_KP_1)) nodoTecla = 1;
    if (IsKeyPressed(KEY_TWO)   || IsKeyPressed(KEY_KP_2)) nodoTecla = 2;
    if (IsKeyPressed(KEY_THREE) || IsKeyPressed(KEY_KP_3)) nodoTecla = 3;
    if (IsKeyPressed(KEY_FOUR)  || IsKeyPressed(KEY_KP_4)) nodoTecla = 4;
    if (IsKeyPressed(KEY_FIVE)  || IsKeyPressed(KEY_KP_5)) nodoTecla = 5;
    if (IsKeyPressed(KEY_SIX)   || IsKeyPressed(KEY_KP_6)) nodoTecla = 6;

    if (nodoTecla != -1) {
        if (m_modoSeleccion == ModoSeleccion::ORIGEN) {
            fijarOrigenNodo(nodoTecla);
        } else {
            fijarDestinoNodo(nodoTecla);
        }
    }

    if (IsKeyPressed(KEY_SPACE)) {
        m_explorandoDijkstra = false;
        m_progresoCadete = 0.0f;
    }

    if (IsKeyPressed(KEY_R)) {
        m_indiceExploracion = 0;
        m_tiempoPasoExploracion = 0.0f;
        m_progresoCadete = 0.0f;
        m_explorandoDijkstra = (!m_rutas.empty() && !m_rutas[0].exploracion.empty());
    }

    if (IsKeyPressed(KEY_P)) {
        m_animacionPausada = !m_animacionPausada;
    }

    // Selección libre en cualquier punto del mapa con el mouse
    Vector2 mousePos = GetMousePosition();
    bool dentroLienzoMapa = (mousePos.x >= 15.0f && mousePos.x <= m_anchoMapa - 15.0f &&
                             mousePos.y >= 78.0f && mousePos.y <= static_cast<float>(m_altoVentana) - 20.0f);

    if (dentroLienzoMapa) {
        bool clickIzquierdo = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        bool clickDerecho = IsMouseButtonPressed(MOUSE_BUTTON_RIGHT);

        if (clickIzquierdo || clickDerecho) {
            // Verificar si el usuario hizo clic sobre un nodo existente
            int nodoTocado = -1;
            for (const auto& nodo : m_grafoBase.obtenerNodos()) {
                if (DistanciaEntrePuntos(mousePos, nodo.posicion) <= 26.0f) {
                    nodoTocado = nodo.id;
                    break;
                }
            }

            if (clickDerecho) {
                // Clic derecho siempre fija rápidamente el Origen en cualquier parte del mapa
                if (nodoTocado != -1) fijarOrigenNodo(nodoTocado);
                else fijarOrigenLibre(mousePos);
            } else {
                if (m_modoSeleccion == ModoSeleccion::ORIGEN) {
                    if (nodoTocado != -1) fijarOrigenNodo(nodoTocado);
                    else fijarOrigenLibre(mousePos);
                } else {
                    if (nodoTocado != -1) fijarDestinoNodo(nodoTocado);
                    else fijarDestinoLibre(mousePos);
                }
            }
        }
    }
}

void Visualizador::actualizarLogica(float deltaTime) {
    if (m_animacionPausada) {
        return;
    }

    // FASE 1: Animación paso a paso de la exploración de Dijkstra
    if (m_explorandoDijkstra && !m_rutas.empty()) {
        m_tiempoPasoExploracion += deltaTime;
        if (m_tiempoPasoExploracion >= m_duracionPaso) {
            m_tiempoPasoExploracion = 0.0f;
            if (m_indiceExploracion + 1 < m_rutas[0].exploracion.size()) {
                m_indiceExploracion++;
            } else {
                m_explorandoDijkstra = false;
                m_progresoCadete = 0.0f;
            }
        }
        return;
    }

    // FASE 2: Simulación del cadete recorriendo la ruta seleccionada
    const RutaDetallada* ruta = obtenerRutaActiva();
    if (ruta && ruta->existeRuta && ruta->secuenciaNodos.size() > 1) {
        m_progresoCadete += m_velocidadAnimacion * deltaTime;
        if (m_progresoCadete > 1.35f) {
            m_progresoCadete = 0.0f;
        }
    }

    float progresoSaturado = std::clamp(m_progresoCadete, 0.0f, 1.0f);
    m_posicionCadete = calcularPosicionInterpoladaRuta(progresoSaturado);
}

Vector2 Visualizador::calcularPosicionInterpoladaRuta(float progreso) const {
    const RutaDetallada* ruta = obtenerRutaActiva();
    if (!ruta || !ruta->existeRuta || ruta->secuenciaNodos.empty()) {
        return m_grafoActivo.obtenerNodo(m_idOrigenActivo).posicion;
    }

    if (ruta->secuenciaNodos.size() == 1 || ruta->distanciaTotal <= 0.0f) {
        return m_grafoActivo.obtenerNodo(ruta->secuenciaNodos[0]).posicion;
    }

    float distanciaObjetivo = progreso * ruta->distanciaTotal;
    float acumulado = 0.0f;

    for (const auto& paso : ruta->pasos) {
        float inicioTramo = acumulado;
        float finTramo = acumulado + paso.distanciaTramo;

        if (distanciaObjetivo <= finTramo || &paso == &ruta->pasos.back()) {
            float t = (distanciaObjetivo - inicioTramo) / (paso.distanciaTramo > 0.0001f ? paso.distanciaTramo : 1.0f);
            t = std::clamp(t, 0.0f, 1.0f);

            Vector2 pOrigen = m_grafoActivo.obtenerNodo(paso.idOrigen).posicion;
            Vector2 pDestino = m_grafoActivo.obtenerNodo(paso.idDestino).posicion;

            return Vector2{
                pOrigen.x + (pDestino.x - pOrigen.x) * t,
                pOrigen.y + (pDestino.y - pOrigen.y) * t
            };
        }
        acumulado = finTramo;
    }

    return m_grafoActivo.obtenerNodo(ruta->secuenciaNodos.back()).posicion;
}

void Visualizador::dibujarMapa() {
    dibujarCuadricula();
    dibujarConexiones();
    dibujarNodos();
    if (!m_explorandoDijkstra) {
        dibujarCadete();
    }

    // Encabezado del mapa con instrucciones de clic libre
    DrawRectangle(20, 14, 520, 54, Color{18, 24, 36, 228});
    DrawRectangleLines(20, 14, 520, 54, m_explorandoDijkstra ? Color{0, 200, 255, 220} : Color{45, 58, 80, 255});

    if (m_explorandoDijkstra && !m_rutas.empty() && m_indiceExploracion < m_rutas[0].exploracion.size()) {
        const auto& paso = m_rutas[0].exploracion[m_indiceExploracion];
        const auto& nodoEval = m_grafoActivo.obtenerNodo(paso.nodoActual);
        char tituloExp[128];
        std::snprintf(tituloExp, sizeof(tituloExp), "DIJKSTRA EVALUANDO (%zu/%zu): %s",
                      m_indiceExploracion + 1, m_rutas[0].exploracion.size(), nodoEval.nombre.c_str());
        DrawText(tituloExp, 34, 22, 14, Color{0, 220, 255, 255});

        char subExp[128];
        std::snprintf(subExp, sizeof(subExp), "Distancia acumulada: %.1f km - Calculando mejor ruta y 2 alternativas...",
                      paso.distanciaAcumulada);
        DrawText(subExp, 34, 44, 11, Color{190, 220, 245, 255});
    } else {
        DrawText("MAPA INTERACTIVO - ELIGE CUALQUIER PUNTO", 34, 22, 14, Color{235, 240, 250, 255});
        const char* modoTxt = (m_modoSeleccion == ModoSeleccion::ORIGEN)
                                  ? "Haz clic en cualquier parte del mapa para fijar tu ORIGEN (Clic der = Origen)"
                                  : "Haz clic en cualquier parte del mapa para fijar el DESTINO";
        DrawText(modoTxt, 34, 44, 11, m_modoSeleccion == ModoSeleccion::ORIGEN ? Color{255, 195, 60, 255} : Color{0, 235, 130, 255});
    }
}

void Visualizador::dibujarCuadricula() {
    Color colorPunto = Color{255, 255, 255, 16};
    for (int x = 30; x < m_anchoMapa; x += 36) {
        for (int y = 30; y < m_altoVentana; y += 36) {
            DrawCircle(x, y, 1.2f, colorPunto);
        }
    }
}

void Visualizador::dibujarConexiones() {
    auto aristas = m_grafoActivo.obtenerAristasUnicas();

    if (m_explorandoDijkstra && !m_rutas.empty()) {
        for (const auto& [u, v, peso, via] : aristas) {
            (void)peso; (void)via;
            Vector2 p1 = m_grafoActivo.obtenerNodo(u).posicion;
            Vector2 p2 = m_grafoActivo.obtenerNodo(v).posicion;
            DrawLineEx(p1, p2, 2.2f, Color{55, 65, 85, 140});
        }

        const auto& exp = m_rutas[0].exploracion;
        for (size_t i = 0; i <= m_indiceExploracion && i < exp.size(); ++i) {
            const auto& paso = exp[i];
            bool esPasoActual = (i == m_indiceExploracion);
            Vector2 pU = m_grafoActivo.obtenerNodo(paso.nodoActual).posicion;

            for (const auto& [v, mejoro] : paso.aristasVistas) {
                Vector2 pV = m_grafoActivo.obtenerNodo(v).posicion;
                if (esPasoActual) {
                    Color col = mejoro ? Color{255, 200, 0, 240} : Color{0, 190, 255, 160};
                    DrawLineEx(pU, pV, mejoro ? 6.0f : 3.5f, col);
                } else if (mejoro) {
                    DrawLineEx(pU, pV, 3.5f, Color{0, 190, 255, 120});
                }
            }
        }

        for (const auto& [u, v, peso, via] : aristas) {
            (void)via;
            Vector2 p1 = m_grafoActivo.obtenerNodo(u).posicion;
            Vector2 p2 = m_grafoActivo.obtenerNodo(v).posicion;
            dibujarEtiquetaDistancia(p1, p2, peso, false, Color{55, 68, 88, 200});
        }
        return;
    }

    // Colores distintivos para Mejor Ruta (#0), Alternativa 1 (#1) y Alternativa 2 (#2)
    const Color coloresRutas[3] = {
        Color{0, 255, 136, 255},   // Ruta 0: Verde Neón (Mejor Ruta)
        Color{0, 195, 255, 230},   // Ruta 1: Azul Cian (Alternativa 1)
        Color{255, 150, 50, 220}   // Ruta 2: Naranja Ámbar (Alternativa 2)
    };

    // 1. Dibujar todas las aristas base no utilizadas en gris tenue
    for (const auto& [u, v, peso, via] : aristas) {
        (void)peso; (void)via;
        Vector2 p1 = m_grafoActivo.obtenerNodo(u).posicion;
        Vector2 p2 = m_grafoActivo.obtenerNodo(v).posicion;
        DrawLineEx(p1, p2, 2.2f, Color{55, 66, 86, 150});
    }

    // 2. Dibujar primero las rutas NO seleccionadas (con ligero desplazamiento perpendicular para que todas sean visibles)
    for (size_t rIdx = m_rutas.size(); rIdx > 0; --rIdx) {
        size_t i = rIdx - 1;
        if (i == m_rutaSeleccionadaIdx) continue;

        Color col = coloresRutas[std::min<size_t>(i, 2)];
        float offset = (i == 1) ? 4.5f : -4.5f;

        for (const auto& paso : m_rutas[i].pasos) {
            Vector2 p1 = m_grafoActivo.obtenerNodo(paso.idOrigen).posicion;
            Vector2 p2 = m_grafoActivo.obtenerNodo(paso.idDestino).posicion;
            Vector2 dir = { p2.x - p1.x, p2.y - p1.y };
            float len = std::max(1.0f, std::sqrt(dir.x * dir.x + dir.y * dir.y));
            Vector2 perp = { (-dir.y / len) * offset, (dir.x / len) * offset };

            DrawLineEx({p1.x + perp.x, p1.y + perp.y}, {p2.x + perp.x, p2.y + perp.y}, 3.2f, Color{col.r, col.g, col.b, 175});
        }
    }

    // 3. Dibujar la ruta seleccionada / principal encima con resplandor neón
    if (!m_rutas.empty()) {
        size_t idx = std::min(m_rutaSeleccionadaIdx, m_rutas.size() - 1);
        Color col = coloresRutas[std::min<size_t>(idx, 2)];
        for (const auto& paso : m_rutas[idx].pasos) {
            Vector2 p1 = m_grafoActivo.obtenerNodo(paso.idOrigen).posicion;
            Vector2 p2 = m_grafoActivo.obtenerNodo(paso.idDestino).posicion;

            DrawLineEx(p1, p2, 13.0f, Color{col.r, col.g, col.b, 48});
            DrawLineEx(p1, p2, 7.5f,  Color{col.r, col.g, col.b, 120});
            DrawLineEx(p1, p2, 4.0f,  col);
        }
    }

    // 4. Etiquetas de distancia en el punto medio de cada tramo
    const RutaDetallada* rutaActiva = obtenerRutaActiva();
    Color colorActiva = coloresRutas[std::min<size_t>(m_rutaSeleccionadaIdx, 2)];
    for (const auto& [u, v, peso, via] : aristas) {
        (void)via;
        bool enRuta = (rutaActiva && rutaActiva->contieneSegmento(u, v));
        Vector2 p1 = m_grafoActivo.obtenerNodo(u).posicion;
        Vector2 p2 = m_grafoActivo.obtenerNodo(v).posicion;
        dibujarEtiquetaDistancia(p1, p2, peso, enRuta, enRuta ? colorActiva : Color{55, 68, 88, 200});
    }
}

void Visualizador::dibujarEtiquetaDistancia(Vector2 p1, Vector2 p2, float distancia, bool enRutaActiva, Color colorBorde) {
    Vector2 puntoMedio = { (p1.x + p2.x) * 0.5f, (p1.y + p2.y) * 0.5f };

    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), "%.1f km", distancia);

    int tamTexto = 10;
    int anchoTexto = MeasureText(buffer, tamTexto);
    int anchoBadge = anchoTexto + 12;
    int altoBadge = 16;

    Rectangle rectBadge = {
        puntoMedio.x - anchoBadge * 0.5f,
        puntoMedio.y - altoBadge * 0.5f,
        static_cast<float>(anchoBadge),
        static_cast<float>(altoBadge)
    };

    if (enRutaActiva) {
        DrawRectangleRounded(rectBadge, 0.45f, 4, Color{12, 26, 22, 240});
        DrawRectangleRoundedLinesEx(rectBadge, 0.45f, 4, 1.4f, colorBorde);
        DrawText(buffer, static_cast<int>(rectBadge.x + 6), static_cast<int>(rectBadge.y + 3), tamTexto, WHITE);
    } else {
        DrawRectangleRounded(rectBadge, 0.45f, 4, Color{22, 28, 40, 205});
        DrawRectangleRoundedLinesEx(rectBadge, 0.45f, 4, 1.0f, colorBorde);
        DrawText(buffer, static_cast<int>(rectBadge.x + 6), static_cast<int>(rectBadge.y + 3), tamTexto, Color{150, 168, 190, 205});
    }
}

void Visualizador::dibujarNodos() {
    float tiempo = static_cast<float>(GetTime());
    const RutaDetallada* rutaActiva = obtenerRutaActiva();

    std::unordered_set<int> nodosExplorados;
    int nodoEvaluandoActualmente = -1;
    if (m_explorandoDijkstra && !m_rutas.empty() && !m_rutas[0].exploracion.empty()) {
        const auto& exp = m_rutas[0].exploracion;
        for (size_t i = 0; i <= m_indiceExploracion && i < exp.size(); ++i) {
            nodosExplorados.insert(exp[i].nodoActual);
        }
        nodoEvaluandoActualmente = exp[m_indiceExploracion].nodoActual;
    }

    for (const auto& nodo : m_grafoActivo.obtenerNodos()) {
        bool esOrigen = (nodo.id == m_idOrigenActivo);
        bool esDestino = (nodo.id == m_idDestinoActivo);
        bool esNodoLibre = (nodo.id >= m_grafoBase.cantidadNodos());
        bool estaEnRuta = !m_explorandoDijkstra && rutaActiva &&
                          (std::find(rutaActiva->secuenciaNodos.begin(),
                                     rutaActiva->secuenciaNodos.end(),
                                     nodo.id) != rutaActiva->secuenciaNodos.end());
        bool siendoEvaluado = (nodo.id == nodoEvaluandoActualmente);
        bool yaExplorado = (nodosExplorados.count(nodo.id) > 0);

        float radioBase = esNodoLibre ? 16.0f : 24.0f;

        if (siendoEvaluado) {
            float pulso = 6.0f + 4.0f * std::sin(tiempo * 9.0f);
            DrawCircleV(nodo.posicion, radioBase + pulso, Color{0, 210, 255, 80});
            DrawCircleLines(static_cast<int>(nodo.posicion.x), static_cast<int>(nodo.posicion.y), radioBase + pulso, Color{0, 220, 255, 220});
        } else if (esDestino) {
            float pulso = 5.0f + 3.5f * std::sin(tiempo * 5.5f);
            DrawCircleV(nodo.posicion, radioBase + pulso, Color{0, 255, 136, 65});
            DrawCircleLines(static_cast<int>(nodo.posicion.x), static_cast<int>(nodo.posicion.y), radioBase + pulso, Color{0, 255, 136, 185});
        }

        if (esOrigen) {
            DrawCircleV(nodo.posicion, radioBase + 5.0f, Color{255, 179, 0, 75});
            DrawCircleLines(static_cast<int>(nodo.posicion.x), static_cast<int>(nodo.posicion.y), radioBase + 5.0f, Color{255, 179, 0, 220});
        }

        Color colorRelleno;
        if (esOrigen) {
            colorRelleno = Color{255, 170, 0, 255};
        } else if (esDestino) {
            colorRelleno = Color{0, 210, 120, 255};
        } else if (siendoEvaluado) {
            colorRelleno = Color{0, 165, 220, 255};
        } else if (yaExplorado) {
            colorRelleno = Color{35, 95, 130, 255};
        } else if (estaEnRuta) {
            colorRelleno = Color{45, 85, 95, 255};
        } else {
            colorRelleno = Color{35, 45, 62, 255};
        }

        DrawCircleV(nodo.posicion, radioBase, colorRelleno);

        Color colorBorde = estaEnRuta ? Color{0, 255, 136, 255} : Color{90, 110, 140, 220};
        if (esOrigen) colorBorde = Color{255, 215, 0, 255};
        if (siendoEvaluado) colorBorde = Color{0, 235, 255, 255};
        DrawCircleLines(static_cast<int>(nodo.posicion.x), static_cast<int>(nodo.posicion.y), radioBase, colorBorde);

        // Texto interno: ID numérico para nodos base, o icono "A"/"B" para pines libres
        const char* textoInterno = nullptr;
        char idBuf[8];
        if (esNodoLibre) {
            textoInterno = esOrigen ? "A" : "B";
        } else {
            std::snprintf(idBuf, sizeof(idBuf), "%d", nodo.id);
            textoInterno = idBuf;
        }
        int anchoId = MeasureText(textoInterno, 15);
        DrawText(textoInterno, static_cast<int>(nodo.posicion.x - anchoId * 0.5f), static_cast<int>(nodo.posicion.y - 7), 15, WHITE);

        if (esOrigen || esDestino) {
            const char* rolTxt = esOrigen ? "ORIGEN" : "DESTINO";
            int wRol = MeasureText(rolTxt, 9);
            Rectangle rRol = { nodo.posicion.x - (wRol + 10) * 0.5f, nodo.posicion.y - radioBase - 19.0f, static_cast<float>(wRol + 10), 15.0f };
            DrawRectangleRounded(rRol, 0.4f, 4, esOrigen ? Color{60, 42, 10, 235} : Color{10, 50, 32, 235});
            DrawRectangleRoundedLinesEx(rRol, 0.4f, 4, 1.0f, esOrigen ? Color{255, 200, 40, 255} : Color{0, 255, 136, 255});
            DrawText(rolTxt, static_cast<int>(rRol.x + 5), static_cast<int>(rRol.y + 3), 9, esOrigen ? Color{255, 215, 80, 255} : Color{160, 255, 210, 255});
        }

        int anchoNombre = MeasureText(nodo.nombre.c_str(), 11);
        Rectangle rectEtiqueta = {
            nodo.posicion.x - (anchoNombre + 12) * 0.5f,
            nodo.posicion.y + radioBase + 6.0f,
            static_cast<float>(anchoNombre + 12),
            18.0f
        };

        DrawRectangleRounded(rectEtiqueta, 0.4f, 4, Color{14, 18, 28, 225});
        DrawRectangleRoundedLinesEx(rectEtiqueta, 0.4f, 4, 1.0f, estaEnRuta ? Color{0, 230, 118, 160} : Color{60, 75, 98, 180});
        DrawText(nodo.nombre.c_str(), static_cast<int>(rectEtiqueta.x + 6), static_cast<int>(rectEtiqueta.y + 3), 11, estaEnRuta ? Color{235, 255, 240, 255} : Color{180, 195, 215, 240});
    }
}

void Visualizador::dibujarCadete() {
    const RutaDetallada* ruta = obtenerRutaActiva();
    if (!ruta || !ruta->existeRuta || ruta->secuenciaNodos.size() <= 1) {
        return;
    }

    float tiempo = static_cast<float>(GetTime());
    bool haLlegado = (m_progresoCadete >= 1.0f);

    float pulsoHalo = 12.0f + 4.0f * std::sin(tiempo * 8.0f);
    DrawCircleV(m_posicionCadete, pulsoHalo, haLlegado ? Color{0, 255, 136, 100} : Color{255, 200, 0, 90});

    DrawCircleV(m_posicionCadete, 9.0f, haLlegado ? Color{0, 230, 118, 255} : Color{255, 215, 0, 255});
    DrawCircleV(m_posicionCadete, 4.0f, Color{20, 25, 35, 255});

    const char* textoEstado = haLlegado ? "ENTREGADO!" : "CADETE";
    int anchoTexto = MeasureText(textoEstado, 10);
    Rectangle rectTag = {
        m_posicionCadete.x - (anchoTexto + 10) * 0.5f,
        m_posicionCadete.y - 25.0f,
        static_cast<float>(anchoTexto + 10),
        16.0f
    };
    DrawRectangleRounded(rectTag, 0.4f, 4, Color{12, 16, 24, 230});
    DrawRectangleRoundedLinesEx(rectTag, 0.4f, 4, 1.0f, haLlegado ? Color{0, 255, 136, 220} : Color{255, 215, 0, 220});
    DrawText(textoEstado, static_cast<int>(rectTag.x + 5), static_cast<int>(rectTag.y + 3), 10, haLlegado ? Color{0, 255, 136, 255} : Color{255, 220, 80, 255});
}

bool Visualizador::dibujarBotonModo(Rectangle rect, const char* texto, bool activo, Color colorActivo) {
    Vector2 mousePos = GetMousePosition();
    bool hover = CheckCollisionPointRec(mousePos, rect);
    bool click = hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

    Color fondo = activo ? Color{
                               static_cast<unsigned char>(colorActivo.r / 5),
                               static_cast<unsigned char>(colorActivo.g / 5),
                               static_cast<unsigned char>(colorActivo.b / 5),
                               255
                           }
                         : (hover ? Color{35, 45, 65, 255} : Color{24, 30, 44, 255});
    Color borde = activo ? colorActivo : Color{60, 75, 100, 255};

    DrawRectangleRounded(rect, 0.3f, 4, fondo);
    DrawRectangleRoundedLinesEx(rect, 0.3f, 4, activo ? 2.0f : 1.0f, borde);

    int tw = MeasureText(texto, 11);
    DrawText(texto, static_cast<int>(rect.x + (rect.width - tw) * 0.5f), static_cast<int>(rect.y + 9), 11, activo ? WHITE : Color{165, 180, 205, 255});
    return click;
}

bool Visualizador::dibujarTarjetaRuta(Rectangle rect, size_t indice, const RutaDetallada& ruta, float distOptima, bool seleccionada, Color colorRuta) {
    Vector2 mousePos = GetMousePosition();
    bool hover = CheckCollisionPointRec(mousePos, rect);
    bool click = hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

    Color fondo = seleccionada ? Color{
                                     static_cast<unsigned char>(colorRuta.r / 7 + 12),
                                     static_cast<unsigned char>(colorRuta.g / 7 + 14),
                                     static_cast<unsigned char>(colorRuta.b / 7 + 18),
                                     255
                                 }
                               : (hover ? Color{32, 42, 58, 255} : Color{24, 31, 44, 255});

    DrawRectangleRounded(rect, 0.25f, 4, fondo);
    DrawRectangleRoundedLinesEx(rect, 0.25f, 4, seleccionada ? 2.0f : 1.0f, seleccionada ? colorRuta : Color{50, 64, 88, 255});

    // Barra vertical de color de la ruta
    DrawRectangle(static_cast<int>(rect.x + 6), static_cast<int>(rect.y + 7), 4, static_cast<int>(rect.height - 14), colorRuta);

    const char* titulo = (indice == 0) ? "MEJOR RUTA (OPTIMA)" : (indice == 1 ? "ALTERNATIVA 1" : "ALTERNATIVA 2");
    DrawText(titulo, static_cast<int>(rect.x + 18), static_cast<int>(rect.y + 7), 11, seleccionada ? colorRuta : Color{210, 225, 240, 255});

    // Distancia y diferencia respecto a la mejor ruta
    char distBuf[48];
    float diff = ruta.distanciaTotal - distOptima;
    if (indice == 0 || diff <= 0.05f) {
        std::snprintf(distBuf, sizeof(distBuf), "%.1f km", ruta.distanciaTotal);
    } else {
        std::snprintf(distBuf, sizeof(distBuf), "%.1f km (+%.1f)", ruta.distanciaTotal, diff);
    }
    int wDist = MeasureText(distBuf, 12);
    DrawText(distBuf, static_cast<int>(rect.x + rect.width - wDist - 10), static_cast<int>(rect.y + 7), 12, WHITE);

    // Tiempo estimado y resumen de paradas
    float tiempoMin = (ruta.distanciaTotal / 40.0f) * 60.0f;
    char subBuf[96];
    std::snprintf(subBuf, sizeof(subBuf), "~%.1f min  |  %zu tramos", tiempoMin, ruta.pasos.size());
    DrawText(subBuf, static_cast<int>(rect.x + 18), static_cast<int>(rect.y + 24), 10, Color{150, 170, 198, 255});

    return click;
}

void Visualizador::dibujarPanelLateral() {
    float inicioX = m_anchoMapa;

    DrawRectangle(static_cast<int>(inicioX), 0, static_cast<int>(m_anchoPanel), m_altoVentana, Color{20, 26, 38, 255});
    DrawLineEx({inicioX, 0}, {inicioX, static_cast<float>(m_altoVentana)}, 2.0f, Color{38, 48, 68, 255});

    float curY = 16.0f;

    // ==========================================
    // SECCIÓN 1: ENCABEZADO Y MODO DE SELECCIÓN
    // ==========================================
    DrawText("DELIVERY ROUTE PLANNER", static_cast<int>(inicioX + 20), static_cast<int>(curY), 17, Color{245, 248, 255, 255});
    curY += 20.0f;
    DrawText("Clic en cualquier punto del mapa para elegir ruta", static_cast<int>(inicioX + 20), static_cast<int>(curY), 11, Color{125, 145, 175, 255});
    curY += 22.0f;

    float anchoMitad = (m_anchoPanel - 48.0f) * 0.5f;
    Rectangle btnModoOrigen = { inicioX + 20, curY, anchoMitad, 29 };
    Rectangle btnModoDestino = { inicioX + 28 + anchoMitad, curY, anchoMitad, 29 };

    if (dibujarBotonModo(btnModoOrigen, "1. Fijar ORIGEN", m_modoSeleccion == ModoSeleccion::ORIGEN, Color{255, 185, 0, 255})) {
        m_modoSeleccion = ModoSeleccion::ORIGEN;
    }
    if (dibujarBotonModo(btnModoDestino, "2. Fijar DESTINO", m_modoSeleccion == ModoSeleccion::DESTINO, Color{0, 235, 130, 255})) {
        m_modoSeleccion = ModoSeleccion::DESTINO;
    }
    curY += 36.0f;

    // Tarjeta resumen Origen -> Destino
    Rectangle rectResumen = { inicioX + 20, curY, m_anchoPanel - 40, 44 };
    DrawRectangleRounded(rectResumen, 0.25f, 4, Color{26, 32, 46, 255});
    DrawRectangleRoundedLinesEx(rectResumen, 0.25f, 4, 1.0f, Color{55, 70, 96, 255});

    const auto& nodoOrig = m_grafoActivo.obtenerNodo(m_idOrigenActivo);
    const auto& nodoDest = m_grafoActivo.obtenerNodo(m_idDestinoActivo);
    char origTxt[64];
    char destTxt[64];
    std::snprintf(origTxt, sizeof(origTxt), "ORIGEN: %s", nodoOrig.nombre.c_str());
    std::snprintf(destTxt, sizeof(destTxt), "DESTINO: %s", nodoDest.nombre.c_str());
    DrawText(origTxt, static_cast<int>(rectResumen.x + 12), static_cast<int>(rectResumen.y + 7), 11, Color{255, 200, 75, 255});
    DrawText(destTxt, static_cast<int>(rectResumen.x + 12), static_cast<int>(rectResumen.y + 24), 11, Color{0, 245, 140, 255});
    curY += 54.0f;

    // ==========================================
    // SECCIÓN 2: MEJOR RUTA + 2 RUTAS ALTERNATIVAS
    // ==========================================
    DrawText("OPCIONES DE RUTA ENCONTRADAS (CLIC PARA VER):", static_cast<int>(inicioX + 20), static_cast<int>(curY), 11, Color{170, 188, 212, 255});
    curY += 18.0f;

    const Color coloresRutas[3] = {
        Color{0, 255, 136, 255},
        Color{0, 195, 255, 255},
        Color{255, 150, 50, 255}
    };

    float distOptima = m_rutas.empty() ? 0.0f : m_rutas[0].distanciaTotal;
    for (size_t i = 0; i < 3; ++i) {
        Rectangle cardRect = { inicioX + 20, curY, m_anchoPanel - 40, 44 };
        if (i < m_rutas.size()) {
            if (dibujarTarjetaRuta(cardRect, i, m_rutas[i], distOptima, (i == m_rutaSeleccionadaIdx), coloresRutas[i])) {
                m_rutaSeleccionadaIdx = i;
                m_explorandoDijkstra = false;
                m_progresoCadete = 0.0f;
            }
        } else {
            DrawRectangleRounded(cardRect, 0.25f, 4, Color{22, 27, 38, 180});
            DrawRectangleRoundedLinesEx(cardRect, 0.25f, 4, 1.0f, Color{42, 52, 72, 180});
            DrawText("Sin ruta alternativa adicional", static_cast<int>(cardRect.x + 14), static_cast<int>(cardRect.y + 16), 11, Color{100, 115, 140, 255});
        }
        curY += 50.0f;
    }

    curY += 6.0f;

    // ==========================================
    // SECCIÓN 3: DESGLOSE PASO A PASO DE LA RUTA ACTIVA
    // ==========================================
    Rectangle rectResultados = { inicioX + 20, curY, m_anchoPanel - 40, 344 };
    DrawRectangleRounded(rectResultados, 0.2f, 4, Color{26, 34, 48, 255});
    Color colorBordePanel = m_explorandoDijkstra ? Color{0, 210, 255, 220} : coloresRutas[std::min<size_t>(m_rutaSeleccionadaIdx, 2)];
    DrawRectangleRoundedLinesEx(rectResultados, 0.2f, 4, 1.5f, colorBordePanel);

    float resY = rectResultados.y + 12.0f;
    const char* tituloDet = m_explorandoDijkstra
                                ? "ANALIZANDO RED VIAL (DIJKSTRA)..."
                                : (m_rutaSeleccionadaIdx == 0 ? "DETALLE: MEJOR RUTA" :
                                  (m_rutaSeleccionadaIdx == 1 ? "DETALLE: ALTERNATIVA 1" : "DETALLE: ALTERNATIVA 2"));
    DrawText(tituloDet, static_cast<int>(rectResultados.x + 14), static_cast<int>(resY), 12, colorBordePanel);
    resY += 20.0f;

    const RutaDetallada* rutaActiva = obtenerRutaActiva();
    if (rutaActiva && rutaActiva->existeRuta) {
        char distBuf[64];
        std::snprintf(distBuf, sizeof(distBuf), "%.1f km", rutaActiva->distanciaTotal);
        DrawText("Distancia Total:", static_cast<int>(rectResultados.x + 14), static_cast<int>(resY + 4), 12, Color{190, 205, 225, 255});
        DrawText(distBuf, static_cast<int>(rectResultados.x + 125), static_cast<int>(resY), 19, colorBordePanel);
        resY += 25.0f;

        float tiempoMinutos = (rutaActiva->distanciaTotal / 40.0f) * 60.0f;
        char tiempoBuf[64];
        std::snprintf(tiempoBuf, sizeof(tiempoBuf), "Tiempo estimado: ~%.1f min (a 40 km/h)", tiempoMinutos);
        DrawText(tiempoBuf, static_cast<int>(rectResultados.x + 14), static_cast<int>(resY), 11, Color{140, 160, 190, 255});
        resY += 18.0f;

        DrawLine(static_cast<int>(rectResultados.x + 14), static_cast<int>(resY),
                 static_cast<int>(rectResultados.x + rectResultados.width - 14), static_cast<int>(resY),
                 Color{45, 60, 84, 255});
        resY += 8.0f;

        DrawText("Paso a paso del recorrido:", static_cast<int>(rectResultados.x + 14), static_cast<int>(resY), 11, Color{220, 230, 245, 255});
        resY += 16.0f;

        int pasoNum = 1;
        for (const auto& paso : rutaActiva->pasos) {
            char encabezadoPaso[128];
            std::snprintf(encabezadoPaso, sizeof(encabezadoPaso), "%d. %s -> %s",
                          pasoNum++, paso.nombreOrigen.c_str(), paso.nombreDestino.c_str());
            DrawText(encabezadoPaso, static_cast<int>(rectResultados.x + 14), static_cast<int>(resY), 11, Color{240, 245, 255, 255});
            resY += 13.0f;

            char detalleVia[128];
            std::snprintf(detalleVia, sizeof(detalleVia), "   [%.1f km por %s]",
                          paso.distanciaTramo, paso.nombreVia.c_str());
            DrawText(detalleVia, static_cast<int>(rectResultados.x + 14), static_cast<int>(resY), 10, colorBordePanel);
            resY += 16.0f;

            if (resY > rectResultados.y + rectResultados.height - 20.0f) {
                break;
            }
        }
    } else {
        DrawText("No existe una ruta disponible", static_cast<int>(rectResultados.x + 14), static_cast<int>(resY), 13, Color{255, 100, 100, 255});
    }

    curY = rectResultados.y + rectResultados.height + 12.0f;

    // ==========================================
    // SECCIÓN 4: BARRA DE PROGRESO Y CONTROLES
    // ==========================================
    float barraW = m_anchoPanel - 40;
    float barraH = 9.0f;
    Rectangle rectBarraFondo = { inicioX + 20, curY, barraW, barraH };
    DrawRectangleRounded(rectBarraFondo, 0.5f, 4, Color{30, 38, 52, 255});

    float progresoVis = (m_explorandoDijkstra && !m_rutas.empty())
                            ? (m_rutas[0].exploracion.empty() ? 0.0f : static_cast<float>(m_indiceExploracion + 1) / static_cast<float>(m_rutas[0].exploracion.size()))
                            : std::clamp(m_progresoCadete, 0.0f, 1.0f);
    Rectangle rectBarraProgreso = { inicioX + 20, curY, barraW * progresoVis, barraH };
    DrawRectangleRounded(rectBarraProgreso, 0.5f, 4, m_explorandoDijkstra ? Color{0, 210, 255, 255} : colorBordePanel);

    curY += 14.0f;
    char cadeteBuf[80];
    if (m_explorandoDijkstra) {
        std::snprintf(cadeteBuf, sizeof(cadeteBuf), "Calculando mejor ruta y alternativas... (%d%%)", static_cast<int>(progresoVis * 100.0f));
    } else {
        std::snprintf(cadeteBuf, sizeof(cadeteBuf), "Progreso entrega: %d%% %s",
                      static_cast<int>(progresoVis * 100.0f),
                      (m_progresoCadete >= 1.0f) ? "- Llega a destino!" : "- En transito...");
    }
    DrawText(cadeteBuf, static_cast<int>(inicioX + 20), static_cast<int>(curY), 11, Color{150, 170, 200, 255});

    curY += 16.0f;
    DrawText("[TAB]: Modo | [0-6]: Nodos | [R]: Dijkstra | [P]: Pausa", static_cast<int>(inicioX + 20), static_cast<int>(curY), 10, Color{110, 130, 160, 255});
}
