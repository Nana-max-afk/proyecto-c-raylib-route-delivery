#include "Visualizador.h"
#include <cmath>
#include <cstdio>
#include <algorithm>
#include <unordered_set>

// Funciones auxiliares de cálculo geométrico
static inline float DistanciaEntrePuntos(Vector2 a, Vector2 b) {
    float dx = b.x - a.x;
    float dy = b.y - a.y;
    return std::sqrt(dx * dx + dy * dy);
}

Visualizador::Visualizador(const Grafo& grafo, int ancho, int alto, const std::string& titulo)
    : m_grafo(grafo),
      m_anchoVentana(ancho),
      m_altoVentana(alto),
      m_titulo(titulo),
      m_nodoOrigen(0),
      m_nodoDestinoSeleccionado(3), // Por defecto: 0 -> 3 (muestra ruta multihop 0 -> 2 -> 3)
      m_modoSeleccion(ModoSeleccion::ORIGEN),
      m_explorandoDijkstra(true),
      m_indiceExploracion(0),
      m_tiempoPasoExploracion(0.0f),
      m_duracionPaso(0.32f),
      m_progresoCadete(0.0f),
      m_velocidadAnimacion(0.24f),
      m_animacionPausada(false),
      m_anchoMapa(730.0f),
      m_anchoPanel(static_cast<float>(ancho) - 730.0f)
{
    // Inicialización del subsistema gráfico Raylib
    InitWindow(m_anchoVentana, m_altoVentana, m_titulo.c_str());
    SetTargetFPS(60);

    // Calcular la ruta óptima inicial y arrancar su animación de exploración
    recalcularYAnimarRuta();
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
        ClearBackground(Color{15, 19, 28, 255}); // Fondo azul espacial oscuro

        // Renderizado del lienzo del mapa (grafo)
        dibujarMapa();

        // Renderizado del panel lateral de control e información
        dibujarPanelLateral();

        EndDrawing();
    }
}

void Visualizador::recalcularYAnimarRuta() {
    m_rutaActual = m_grafo.calcularRutaDijkstra(m_nodoOrigen, m_nodoDestinoSeleccionado);
    m_progresoCadete = 0.0f;
    m_posicionCadete = calcularPosicionInterpoladaRuta(0.0f);

    // Iniciar fase de exploración paso a paso de Dijkstra
    m_indiceExploracion = 0;
    m_tiempoPasoExploracion = 0.0f;
    m_explorandoDijkstra = !m_rutaActual.exploracion.empty();
}

void Visualizador::seleccionarOrigen(int nuevoOrigen) {
    if (nuevoOrigen < 0 || nuevoOrigen >= m_grafo.cantidadNodos()) {
        return;
    }
    if (nuevoOrigen == m_nodoDestinoSeleccionado) {
        // Si elige como origen el mismo nodo que era destino, intercambiamos ambos
        m_nodoDestinoSeleccionado = m_nodoOrigen;
    }
    m_nodoOrigen = nuevoOrigen;
    // Tras elegir su ubicación de origen, pasamos automáticamente a elegir destino para agilizar
    m_modoSeleccion = ModoSeleccion::DESTINO;
    recalcularYAnimarRuta();
}

void Visualizador::seleccionarDestino(int nuevoDestino) {
    if (nuevoDestino < 0 || nuevoDestino >= m_grafo.cantidadNodos()) {
        return;
    }
    if (nuevoDestino == m_nodoOrigen) {
        // Si elige como destino el mismo nodo que era origen, intercambiamos ambos
        m_nodoOrigen = m_nodoDestinoSeleccionado;
    }
    m_nodoDestinoSeleccionado = nuevoDestino;
    recalcularYAnimarRuta();
}

void Visualizador::procesarEntrada() {
    // Alternar modo de selección (Origen / Destino) con TAB
    if (IsKeyPressed(KEY_TAB)) {
        m_modoSeleccion = (m_modoSeleccion == ModoSeleccion::ORIGEN)
                              ? ModoSeleccion::DESTINO
                              : ModoSeleccion::ORIGEN;
    }

    // Selección mediante atajos del teclado numérico [0..6] según el modo activo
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
            seleccionarOrigen(nodoTecla);
        } else {
            seleccionarDestino(nodoTecla);
        }
    }

    // Barra espaciadora: reiniciar recorrido del cadete
    if (IsKeyPressed(KEY_SPACE)) {
        m_explorandoDijkstra = false;
        m_progresoCadete = 0.0f;
    }

    // Tecla R: volver a mostrar cómo Dijkstra explora y elige el camino
    if (IsKeyPressed(KEY_R)) {
        recalcularYAnimarRuta();
    }

    // Tecla P: pausar / reanudar
    if (IsKeyPressed(KEY_P)) {
        m_animacionPausada = !m_animacionPausada;
    }

    // Interacción con el mouse sobre los nodos del mapa
    Vector2 mousePos = GetMousePosition();
    if (mousePos.x < m_anchoMapa) {
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            for (const auto& nodo : m_grafo.obtenerNodos()) {
                if (DistanciaEntrePuntos(mousePos, nodo.posicion) <= 28.0f) {
                    if (m_modoSeleccion == ModoSeleccion::ORIGEN) {
                        seleccionarOrigen(nodo.id);
                    } else {
                        seleccionarDestino(nodo.id);
                    }
                    break;
                }
            }
        } else if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
            // Clic derecho siempre fija rápidamente la ubicación de origen
            for (const auto& nodo : m_grafo.obtenerNodos()) {
                if (DistanciaEntrePuntos(mousePos, nodo.posicion) <= 28.0f) {
                    seleccionarOrigen(nodo.id);
                    break;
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
    if (m_explorandoDijkstra) {
        m_tiempoPasoExploracion += deltaTime;
        if (m_tiempoPasoExploracion >= m_duracionPaso) {
            m_tiempoPasoExploracion = 0.0f;
            if (m_indiceExploracion + 1 < m_rutaActual.exploracion.size()) {
                m_indiceExploracion++;
            } else {
                // Terminó la exploración -> iluminar ruta óptima y lanzar al cadete
                m_explorandoDijkstra = false;
                m_progresoCadete = 0.0f;
            }
        }
        return;
    }

    // FASE 2: Simulación del cadete recorriendo el camino óptimo
    if (m_rutaActual.existeRuta && m_rutaActual.secuenciaNodos.size() > 1) {
        m_progresoCadete += m_velocidadAnimacion * deltaTime;

        // Bucle continuo de entrega con pausa breve al llegar a destino
        if (m_progresoCadete > 1.35f) {
            m_progresoCadete = 0.0f;
        }
    }

    float progresoSaturado = std::clamp(m_progresoCadete, 0.0f, 1.0f);
    m_posicionCadete = calcularPosicionInterpoladaRuta(progresoSaturado);
}

Vector2 Visualizador::calcularPosicionInterpoladaRuta(float progreso) const {
    if (!m_rutaActual.existeRuta || m_rutaActual.secuenciaNodos.empty()) {
        return m_grafo.obtenerNodo(m_nodoOrigen).posicion;
    }

    if (m_rutaActual.secuenciaNodos.size() == 1 || m_rutaActual.distanciaTotal <= 0.0f) {
        return m_grafo.obtenerNodo(m_rutaActual.secuenciaNodos[0]).posicion;
    }

    float distanciaObjetivo = progreso * m_rutaActual.distanciaTotal;
    float acumulado = 0.0f;

    for (const auto& paso : m_rutaActual.pasos) {
        float inicioTramo = acumulado;
        float finTramo = acumulado + paso.distanciaTramo;

        if (distanciaObjetivo <= finTramo || &paso == &m_rutaActual.pasos.back()) {
            float t = (distanciaObjetivo - inicioTramo) / (paso.distanciaTramo > 0.0001f ? paso.distanciaTramo : 1.0f);
            t = std::clamp(t, 0.0f, 1.0f);

            Vector2 pOrigen = m_grafo.obtenerNodo(paso.idOrigen).posicion;
            Vector2 pDestino = m_grafo.obtenerNodo(paso.idDestino).posicion;

            return Vector2{
                pOrigen.x + (pDestino.x - pOrigen.x) * t,
                pOrigen.y + (pDestino.y - pOrigen.y) * t
            };
        }
        acumulado = finTramo;
    }

    return m_grafo.obtenerNodo(m_rutaActual.secuenciaNodos.back()).posicion;
}

void Visualizador::dibujarMapa() {
    dibujarCuadricula();
    dibujarConexiones();
    dibujarNodos();
    if (!m_explorandoDijkstra) {
        dibujarCadete();
    }

    // Encabezado del mapa logístico con estado en tiempo real
    DrawRectangle(20, 16, 480, 52, Color{18, 24, 36, 225});
    DrawRectangleLines(20, 16, 480, 52, m_explorandoDijkstra ? Color{0, 200, 255, 220} : Color{45, 58, 80, 255});

    if (m_explorandoDijkstra && m_indiceExploracion < m_rutaActual.exploracion.size()) {
        const auto& paso = m_rutaActual.exploracion[m_indiceExploracion];
        const auto& nodoEval = m_grafo.obtenerNodo(paso.nodoActual);
        char tituloExp[128];
        std::snprintf(tituloExp, sizeof(tituloExp), "DIJKSTRA EVALUANDO (%zu/%zu): %s",
                      m_indiceExploracion + 1, m_rutaActual.exploracion.size(), nodoEval.nombre.c_str());
        DrawText(tituloExp, 34, 24, 14, Color{0, 220, 255, 255});

        char subExp[128];
        std::snprintf(subExp, sizeof(subExp), "Distancia confirmada desde origen: %.1f km - Relajando vecinos...",
                      paso.distanciaAcumulada);
        DrawText(subExp, 34, 44, 11, Color{190, 220, 245, 255});
    } else {
        DrawText("MAPA LOGISTICO URBANO - RUTA OPTIMA", 34, 24, 15, Color{235, 240, 250, 255});
        const char* modoTxt = (m_modoSeleccion == ModoSeleccion::ORIGEN)
                                  ? "Modo activo: Clic en un nodo para elegir ORIGEN"
                                  : "Modo activo: Clic en un nodo para elegir DESTINO";
        DrawText(modoTxt, 34, 45, 11, m_modoSeleccion == ModoSeleccion::ORIGEN ? Color{255, 195, 60, 255} : Color{0, 235, 130, 255});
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
    auto aristas = m_grafo.obtenerAristasUnicas();

    if (m_explorandoDijkstra) {
        // Durante la fase de exploración de Dijkstra:
        // 1. Dibujar todas las aristas base en gris tenue
        for (const auto& [u, v, peso, via] : aristas) {
            Vector2 p1 = m_grafo.obtenerNodo(u).posicion;
            Vector2 p2 = m_grafo.obtenerNodo(v).posicion;
            DrawLineEx(p1, p2, 2.5f, Color{55, 65, 85, 150});
        }

        // 2. Resaltar las aristas ya evaluadas en pasos anteriores (cian tenue) y el paso actual (cian/ámbar brillante)
        for (size_t i = 0; i <= m_indiceExploracion && i < m_rutaActual.exploracion.size(); ++i) {
            const auto& paso = m_rutaActual.exploracion[i];
            bool esPasoActual = (i == m_indiceExploracion);
            Vector2 pU = m_grafo.obtenerNodo(paso.nodoActual).posicion;

            for (const auto& [v, mejoro] : paso.aristasVistas) {
                Vector2 pV = m_grafo.obtenerNodo(v).posicion;
                if (esPasoActual) {
                    Color col = mejoro ? Color{255, 200, 0, 240} : Color{0, 190, 255, 160};
                    DrawLineEx(pU, pV, mejoro ? 6.0f : 3.5f, col);
                } else if (mejoro) {
                    DrawLineEx(pU, pV, 3.5f, Color{0, 190, 255, 120});
                }
            }
        }

        // 3. Dibujar etiquetas de peso
        for (const auto& [u, v, peso, via] : aristas) {
            Vector2 p1 = m_grafo.obtenerNodo(u).posicion;
            Vector2 p2 = m_grafo.obtenerNodo(v).posicion;
            dibujarEtiquetaDistancia(p1, p2, peso, via, false);
        }
        return;
    }

    // FASE NORMAL (Ruta óptima elegida):
    // PASO 1: Conexiones regulares (no óptimas en gris tenue)
    for (const auto& [u, v, peso, via] : aristas) {
        bool enRuta = m_rutaActual.contieneSegmento(u, v);
        if (!enRuta) {
            Vector2 p1 = m_grafo.obtenerNodo(u).posicion;
            Vector2 p2 = m_grafo.obtenerNodo(v).posicion;
            DrawLineEx(p1, p2, 2.5f, Color{60, 72, 92, 170});
        }
    }

    // PASO 2: Conexiones de la RUTA ÓPTIMA iluminadas en verde brillante
    for (const auto& [u, v, peso, via] : aristas) {
        bool enRuta = m_rutaActual.contieneSegmento(u, v);
        if (enRuta) {
            Vector2 p1 = m_grafo.obtenerNodo(u).posicion;
            Vector2 p2 = m_grafo.obtenerNodo(v).posicion;

            DrawLineEx(p1, p2, 12.0f, Color{0, 230, 118, 50});
            DrawLineEx(p1, p2, 7.0f,  Color{0, 255, 136, 120});
            DrawLineEx(p1, p2, 3.5f,  Color{0, 255, 136, 255});
        }
    }

    // PASO 3: Etiquetas de distancia
    for (const auto& [u, v, peso, via] : aristas) {
        bool enRuta = m_rutaActual.contieneSegmento(u, v);
        Vector2 p1 = m_grafo.obtenerNodo(u).posicion;
        Vector2 p2 = m_grafo.obtenerNodo(v).posicion;
        dibujarEtiquetaDistancia(p1, p2, peso, via, enRuta);
    }
}

void Visualizador::dibujarEtiquetaDistancia(Vector2 p1, Vector2 p2, float distancia, const std::string& via, bool enRutaOptima) {
    (void)via;
    Vector2 puntoMedio = { (p1.x + p2.x) * 0.5f, (p1.y + p2.y) * 0.5f };

    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), "%.1f km", distancia);

    int tamTexto = 11;
    int anchoTexto = MeasureText(buffer, tamTexto);
    int anchoBadge = anchoTexto + 14;
    int altoBadge = 18;

    Rectangle rectBadge = {
        puntoMedio.x - anchoBadge * 0.5f,
        puntoMedio.y - altoBadge * 0.5f,
        static_cast<float>(anchoBadge),
        static_cast<float>(altoBadge)
    };

    if (enRutaOptima) {
        DrawRectangleRounded(rectBadge, 0.45f, 4, Color{12, 30, 22, 240});
        DrawRectangleRoundedLinesEx(rectBadge, 0.45f, 4, 1.5f, Color{0, 255, 136, 255});
        DrawText(buffer, static_cast<int>(rectBadge.x + 7), static_cast<int>(rectBadge.y + 4), tamTexto, Color{220, 255, 230, 255});
    } else {
        DrawRectangleRounded(rectBadge, 0.45f, 4, Color{22, 28, 40, 210});
        DrawRectangleRoundedLinesEx(rectBadge, 0.45f, 4, 1.0f, Color{55, 68, 88, 200});
        DrawText(buffer, static_cast<int>(rectBadge.x + 7), static_cast<int>(rectBadge.y + 4), tamTexto, Color{150, 168, 190, 210});
    }
}

void Visualizador::dibujarNodos() {
    float tiempo = static_cast<float>(GetTime());

    // Conjuntos para saber qué nodos ya fueron evaluados durante la animación de Dijkstra
    std::unordered_set<int> nodosExplorados;
    int nodoEvaluandoActualmente = -1;
    if (m_explorandoDijkstra && !m_rutaActual.exploracion.empty()) {
        for (size_t i = 0; i <= m_indiceExploracion && i < m_rutaActual.exploracion.size(); ++i) {
            nodosExplorados.insert(m_rutaActual.exploracion[i].nodoActual);
        }
        nodoEvaluandoActualmente = m_rutaActual.exploracion[m_indiceExploracion].nodoActual;
    }

    for (const auto& nodo : m_grafo.obtenerNodos()) {
        bool esOrigen = (nodo.id == m_nodoOrigen);
        bool esDestino = (nodo.id == m_nodoDestinoSeleccionado);
        bool estaEnRuta = !m_explorandoDijkstra &&
                          (std::find(m_rutaActual.secuenciaNodos.begin(),
                                     m_rutaActual.secuenciaNodos.end(),
                                     nodo.id) != m_rutaActual.secuenciaNodos.end());
        bool siendoEvaluado = (nodo.id == nodoEvaluandoActualmente);
        bool yaExplorado = (nodosExplorados.count(nodo.id) > 0);

        float radioBase = 25.0f;

        if (siendoEvaluado) {
            float pulso = 6.0f + 4.0f * std::sin(tiempo * 9.0f);
            DrawCircleV(nodo.posicion, radioBase + pulso, Color{0, 210, 255, 80});
            DrawCircleLines(static_cast<int>(nodo.posicion.x), static_cast<int>(nodo.posicion.y), radioBase + pulso, Color{0, 220, 255, 220});
        } else if (esDestino) {
            float pulso = 5.0f + 3.5f * std::sin(tiempo * 5.5f);
            DrawCircleV(nodo.posicion, radioBase + pulso, Color{0, 255, 136, 60});
            DrawCircleLines(static_cast<int>(nodo.posicion.x), static_cast<int>(nodo.posicion.y), radioBase + pulso, Color{0, 255, 136, 180});
        }

        if (esOrigen) {
            DrawCircleV(nodo.posicion, radioBase + 5.0f, Color{255, 179, 0, 70});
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

        // Identificador numérico centrado dentro del nodo
        char idTexto[8];
        std::snprintf(idTexto, sizeof(idTexto), "%d", nodo.id);
        int anchoId = MeasureText(idTexto, 16);
        DrawText(idTexto, static_cast<int>(nodo.posicion.x - anchoId * 0.5f), static_cast<int>(nodo.posicion.y - 8), 16, WHITE);

        // Etiqueta superior si es Origen o Destino
        if (esOrigen || esDestino) {
            const char* rolTxt = esOrigen ? "ORIGEN" : "DESTINO";
            int wRol = MeasureText(rolTxt, 9);
            Rectangle rRol = { nodo.posicion.x - (wRol + 10) * 0.5f, nodo.posicion.y - radioBase - 20.0f, static_cast<float>(wRol + 10), 15.0f };
            DrawRectangleRounded(rRol, 0.4f, 4, esOrigen ? Color{60, 42, 10, 235} : Color{10, 50, 32, 235});
            DrawRectangleRoundedLinesEx(rRol, 0.4f, 4, 1.0f, esOrigen ? Color{255, 200, 40, 255} : Color{0, 255, 136, 255});
            DrawText(rolTxt, static_cast<int>(rRol.x + 5), static_cast<int>(rRol.y + 3), 9, esOrigen ? Color{255, 215, 80, 255} : Color{160, 255, 210, 255});
        }

        // Nombre del nodo debajo del círculo
        int anchoNombre = MeasureText(nodo.nombre.c_str(), 12);
        Rectangle rectEtiqueta = {
            nodo.posicion.x - (anchoNombre + 14) * 0.5f,
            nodo.posicion.y + radioBase + 8.0f,
            static_cast<float>(anchoNombre + 14),
            20.0f
        };

        DrawRectangleRounded(rectEtiqueta, 0.4f, 4, Color{14, 18, 28, 225});
        DrawRectangleRoundedLinesEx(rectEtiqueta, 0.4f, 4, 1.0f, estaEnRuta ? Color{0, 230, 118, 160} : Color{60, 75, 98, 180});
        DrawText(nodo.nombre.c_str(), static_cast<int>(rectEtiqueta.x + 7), static_cast<int>(rectEtiqueta.y + 4), 12, estaEnRuta ? Color{235, 255, 240, 255} : Color{180, 195, 215, 240});
    }
}

void Visualizador::dibujarCadete() {
    if (!m_rutaActual.existeRuta || m_rutaActual.secuenciaNodos.size() <= 1) {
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

bool Visualizador::dibujarBoton(Rectangle rect, const char* texto, const char* etiquetaEstado, const char* atajo, bool esOrigen, bool esDestino, Color colorAcento) {
    Vector2 mousePos = GetMousePosition();
    bool hover = CheckCollisionPointRec(mousePos, rect);
    bool click = hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

    Color colorFondo;
    Color colorBorde;

    if (esOrigen) {
        colorFondo = Color{45, 36, 16, 255};
        colorBorde = Color{255, 185, 0, 255};
    } else if (esDestino) {
        colorFondo = Color{18, 46, 36, 255};
        colorBorde = Color{0, 255, 136, 255};
    } else if (hover) {
        colorFondo = Color{35, 45, 65, 255};
        colorBorde = Color{100, 130, 170, 255};
    } else {
        colorFondo = Color{24, 30, 44, 255};
        colorBorde = Color{48, 60, 82, 255};
    }

    DrawRectangleRounded(rect, 0.25f, 4, colorFondo);
    DrawRectangleRoundedLinesEx(rect, 0.25f, 4, (esOrigen || esDestino) ? 1.8f : 1.0f, colorBorde);

    DrawCircle(static_cast<int>(rect.x + 15), static_cast<int>(rect.y + rect.height * 0.5f), 5.0f, colorAcento);
    DrawText(texto, static_cast<int>(rect.x + 28), static_cast<int>(rect.y + 8), 12, (esOrigen || esDestino) ? WHITE : Color{210, 222, 240, 255});

    if (etiquetaEstado[0] != '\0') {
        int ew = MeasureText(etiquetaEstado, 9);
        DrawText(etiquetaEstado, static_cast<int>(rect.x + rect.width - ew - 36), static_cast<int>(rect.y + 9), 9,
                 esOrigen ? Color{255, 200, 60, 255} : Color{0, 255, 136, 255});
    }

    DrawText(atajo, static_cast<int>(rect.x + rect.width - 28), static_cast<int>(rect.y + 8), 11,
             (esOrigen || esDestino) ? WHITE : Color{120, 140, 170, 255});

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
    DrawText("CENTRO DE OPERACIONES", static_cast<int>(inicioX + 20), static_cast<int>(curY), 17, Color{245, 248, 255, 255});
    curY += 20.0f;
    DrawText("Elige tu ubicacion y destino (Dijkstra)", static_cast<int>(inicioX + 20), static_cast<int>(curY), 11, Color{125, 145, 175, 255});
    curY += 20.0f;

    // Botones de modo: Elegir ORIGEN | Elegir DESTINO
    float anchoMitad = (m_anchoPanel - 48.0f) * 0.5f;
    Rectangle btnModoOrigen = { inicioX + 20, curY, anchoMitad, 28 };
    Rectangle btnModoDestino = { inicioX + 28 + anchoMitad, curY, anchoMitad, 28 };

    if (dibujarBotonModo(btnModoOrigen, "1. Elegir ORIGEN", m_modoSeleccion == ModoSeleccion::ORIGEN, Color{255, 185, 0, 255})) {
        m_modoSeleccion = ModoSeleccion::ORIGEN;
    }
    if (dibujarBotonModo(btnModoDestino, "2. Elegir DESTINO", m_modoSeleccion == ModoSeleccion::DESTINO, Color{0, 235, 130, 255})) {
        m_modoSeleccion = ModoSeleccion::DESTINO;
    }
    curY += 34.0f;

    // Tarjeta resumen Origen -> Destino
    Rectangle rectResumen = { inicioX + 20, curY, m_anchoPanel - 40, 36 };
    DrawRectangleRounded(rectResumen, 0.25f, 4, Color{26, 32, 46, 255});
    DrawRectangleRoundedLinesEx(rectResumen, 0.25f, 4, 1.0f, Color{55, 70, 96, 255});

    char rutaResumen[128];
    std::snprintf(rutaResumen, sizeof(rutaResumen), "%s  ->  %s",
                  m_grafo.obtenerNodo(m_nodoOrigen).nombre.c_str(),
                  m_grafo.obtenerNodo(m_nodoDestinoSeleccionado).nombre.c_str());
    DrawText("TRAYECTO ACTUAL:", static_cast<int>(rectResumen.x + 10), static_cast<int>(rectResumen.y + 5), 9, Color{150, 170, 200, 255});
    DrawText(rutaResumen, static_cast<int>(rectResumen.x + 10), static_cast<int>(rectResumen.y + 18), 11, WHITE);
    curY += 44.0f;

    // ==========================================
    // SECCIÓN 2: LISTA COMPLETA DE UBICACIONES (0..6)
    // ==========================================
    const auto& nodos = m_grafo.obtenerNodos();
    for (size_t i = 0; i < nodos.size(); ++i) {
        Rectangle btnRect = { inicioX + 20, curY, m_anchoPanel - 40, 27 };
        char atajo[8];
        std::snprintf(atajo, sizeof(atajo), "[%d]", nodos[i].id);

        bool esOrigen = (m_nodoOrigen == nodos[i].id);
        bool esDestino = (m_nodoDestinoSeleccionado == nodos[i].id);
        const char* etiqueta = esOrigen ? "ORIGEN" : (esDestino ? "DESTINO" : "");

        if (dibujarBoton(btnRect, nodos[i].nombre.c_str(), etiqueta, atajo, esOrigen, esDestino, nodos[i].color)) {
            if (m_modoSeleccion == ModoSeleccion::ORIGEN) {
                seleccionarOrigen(nodos[i].id);
            } else {
                seleccionarDestino(nodos[i].id);
            }
        }
        curY += 31.0f;
    }

    curY += 8.0f;

    // ==========================================
    // SECCIÓN 3: RESULTADOS Y DESGLOSE PASO A PASO
    // ==========================================
    Rectangle rectResultados = { inicioX + 20, curY, m_anchoPanel - 40, 248 };
    DrawRectangleRounded(rectResultados, 0.2f, 4, Color{26, 34, 48, 255});
    DrawRectangleRoundedLinesEx(rectResultados, 0.2f, 4, 1.5f, m_explorandoDijkstra ? Color{0, 210, 255, 220} : Color{45, 60, 84, 255});

    float resY = rectResultados.y + 12.0f;
    DrawText(m_explorandoDijkstra ? "ANALIZANDO RUTAS (DIJKSTRA)..." : "ITINERARIO OPTIMO (DIJKSTRA):",
             static_cast<int>(rectResultados.x + 14), static_cast<int>(resY), 12,
             m_explorandoDijkstra ? Color{0, 220, 255, 255} : Color{0, 255, 136, 255});
    resY += 20.0f;

    if (m_rutaActual.existeRuta) {
        char distBuf[64];
        std::snprintf(distBuf, sizeof(distBuf), "%.1f km", m_rutaActual.distanciaTotal);
        DrawText("Distancia Total:", static_cast<int>(rectResultados.x + 14), static_cast<int>(resY + 4), 12, Color{190, 205, 225, 255});
        DrawText(distBuf, static_cast<int>(rectResultados.x + 125), static_cast<int>(resY), 19, Color{0, 255, 136, 255});
        resY += 25.0f;

        float tiempoMinutos = (m_rutaActual.distanciaTotal / 40.0f) * 60.0f;
        char tiempoBuf[64];
        std::snprintf(tiempoBuf, sizeof(tiempoBuf), "Tiempo estimado: ~%.1f min (a 40 km/h)", tiempoMinutos);
        DrawText(tiempoBuf, static_cast<int>(rectResultados.x + 14), static_cast<int>(resY), 11, Color{140, 160, 190, 255});
        resY += 18.0f;

        DrawLine(static_cast<int>(rectResultados.x + 14), static_cast<int>(resY),
                 static_cast<int>(rectResultados.x + rectResultados.width - 14), static_cast<int>(resY),
                 Color{45, 60, 84, 255});
        resY += 8.0f;

        DrawText("Paso a paso de la ruta:", static_cast<int>(rectResultados.x + 14), static_cast<int>(resY), 11, Color{220, 230, 245, 255});
        resY += 15.0f;

        int pasoNum = 1;
        for (const auto& paso : m_rutaActual.pasos) {
            char encabezadoPaso[128];
            std::snprintf(encabezadoPaso, sizeof(encabezadoPaso), "%d. %s -> %s",
                          pasoNum++, paso.nombreOrigen.c_str(), paso.nombreDestino.c_str());
            DrawText(encabezadoPaso, static_cast<int>(rectResultados.x + 14), static_cast<int>(resY), 11, Color{240, 245, 255, 255});
            resY += 13.0f;

            char detalleVia[128];
            std::snprintf(detalleVia, sizeof(detalleVia), "   [%.1f km por %s]",
                          paso.distanciaTramo, paso.nombreVia.c_str());
            DrawText(detalleVia, static_cast<int>(rectResultados.x + 14), static_cast<int>(resY), 10, Color{0, 230, 118, 220});
            resY += 15.0f;

            if (resY > rectResultados.y + rectResultados.height - 22.0f) {
                break;
            }
        }
    } else {
        DrawText("No existe una ruta disponible", static_cast<int>(rectResultados.x + 14), static_cast<int>(resY), 13, Color{255, 100, 100, 255});
    }

    curY = rectResultados.y + rectResultados.height + 10.0f;

    // ==========================================
    // SECCIÓN 4: BARRA DE PROGRESO Y CONTROLES
    // ==========================================
    float barraW = m_anchoPanel - 40;
    float barraH = 9.0f;
    Rectangle rectBarraFondo = { inicioX + 20, curY, barraW, barraH };
    DrawRectangleRounded(rectBarraFondo, 0.5f, 4, Color{30, 38, 52, 255});

    float progresoVis = m_explorandoDijkstra
                            ? (m_rutaActual.exploracion.empty() ? 0.0f : static_cast<float>(m_indiceExploracion + 1) / static_cast<float>(m_rutaActual.exploracion.size()))
                            : std::clamp(m_progresoCadete, 0.0f, 1.0f);
    Rectangle rectBarraProgreso = { inicioX + 20, curY, barraW * progresoVis, barraH };
    DrawRectangleRounded(rectBarraProgreso, 0.5f, 4, m_explorandoDijkstra ? Color{0, 210, 255, 255} : Color{0, 255, 136, 255});

    curY += 14.0f;
    char cadeteBuf[80];
    if (m_explorandoDijkstra) {
        std::snprintf(cadeteBuf, sizeof(cadeteBuf), "Calculando camino optimo... (%d%%)", static_cast<int>(progresoVis * 100.0f));
    } else {
        std::snprintf(cadeteBuf, sizeof(cadeteBuf), "Progreso entrega: %d%% %s",
                      static_cast<int>(progresoVis * 100.0f),
                      (m_progresoCadete >= 1.0f) ? "- Llega a destino!" : "- En transito...");
    }
    DrawText(cadeteBuf, static_cast<int>(inicioX + 20), static_cast<int>(curY), 11, Color{150, 170, 200, 255});

    curY += 16.0f;
    DrawText("[TAB]: Modo  |  [R]: Ver Dijkstra  |  [P]: Pausa", static_cast<int>(inicioX + 20), static_cast<int>(curY), 10, Color{110, 130, 160, 255});
}
