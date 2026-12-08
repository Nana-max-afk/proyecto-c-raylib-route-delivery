#include <iostream>
#include <iomanip>
#include "Grafo.h"
#include "Visualizador.h"

int main() {
    std::cout << "============================================================\n";
    std::cout << "  SISTEMA DE DELIVERY Y ENTRAGAS - RUTAS OPTIMAS (DIJKSTRA) \n";
    std::cout << "  Desarrollado en C++17 y Raylib 2D\n";
    std::cout << "============================================================\n\n";

    // 1. Instanciación del Grafo
    Grafo grafoCiudad;

    // 2. Registro de Nodos (Puntos clave de la ciudad)
    // Nodo 0: Depósito Central (Origen de todos los envíos)
    grafoCiudad.agregarNodo("Deposito Central", "Hub Logistico Principal",
                           Vector2{360.0f, 360.0f}, Color{255, 170, 0, 255});

    // Nodo 1: Zona Norte
    grafoCiudad.agregarNodo("Zona Norte", "Area Residencial y Parques",
                           Vector2{360.0f, 130.0f}, Color{70, 130, 180, 255});

    // Nodo 2: Centro Comercial
    grafoCiudad.agregarNodo("Centro Comercial", "Distrito de Retail y Tiendas",
                           Vector2{570.0f, 210.0f}, Color{147, 112, 219, 255});

    // Nodo 3: Zona Este
    grafoCiudad.agregarNodo("Zona Este", "Parque Empresarial y Tecnologico",
                           Vector2{600.0f, 470.0f}, Color{60, 179, 113, 255});

    // Nodo 4: Zona Sur
    grafoCiudad.agregarNodo("Zona Sur", "Distrito Financiero y Hoteles",
                           Vector2{450.0f, 610.0f}, Color{220, 100, 100, 255});

    // Nodo 5: Zona Sudoeste
    grafoCiudad.agregarNodo("Zona Sudoeste", "Complejo Hospitalario y Escuelas",
                           Vector2{200.0f, 590.0f}, Color{218, 165, 32, 255});

    // Nodo 6: Zona Oeste
    grafoCiudad.agregarNodo("Zona Oeste", "Terminal de Cargas y Ferrocarril",
                           Vector2{130.0f, 320.0f}, Color{100, 149, 237, 255});

    // 3. Registro de Aristas Ponderadas (Conexiones viales y distancias en km)
    // Conexiones radiales desde el Depósito Central (Nodo 0)
    grafoCiudad.agregarArista(0, 1, 4.0f, "Av. Central Norte");
    grafoCiudad.agregarArista(0, 2, 3.0f, "Bvd. San Martin");
    grafoCiudad.agregarArista(0, 3, 7.5f, "Autopista del Este");     // Ruta directa larga
    grafoCiudad.agregarArista(0, 4, 8.0f, "Av. Costanera Sur");      // Ruta directa larga
    grafoCiudad.agregarArista(0, 5, 3.5f, "Paseo Ribereno");
    grafoCiudad.agregarArista(0, 6, 3.8f, "Av. de las Industrias");

    // Conexiones perimetrales e inter-zonas (crean caminos alternativos optimizables)
    grafoCiudad.agregarArista(1, 2, 3.2f, "Circunvalacion Norte");
    grafoCiudad.agregarArista(1, 6, 4.5f, "Av. Circunvalacion Oeste");
    grafoCiudad.agregarArista(2, 3, 3.2f, "Av. del Comercio");       // Permite 0->2->3 = 6.2 km (< 7.5 km)
    grafoCiudad.agregarArista(3, 4, 4.2f, "Autopista Diagonal Este");
    grafoCiudad.agregarArista(4, 5, 3.1f, "Corredor Sur");           // Permite 0->5->4 = 6.6 km (< 8.0 km)
    grafoCiudad.agregarArista(5, 6, 4.0f, "Ruta Perimetral 10");

    std::cout << "[INFO] Grafo inicializado con " << grafoCiudad.cantidadNodos() << " nodos.\n";
    std::cout << "[INFO] Rutas calculables desde el Deposito Central (Nodo 0):\n";

    for (int destino = 1; destino < grafoCiudad.cantidadNodos(); ++destino) {
        auto ruta = grafoCiudad.calcularRutaDijkstra(0, destino);
        std::cout << "  -> Destino [" << destino << "] " 
                  << std::left << std::setw(18) << grafoCiudad.obtenerNodo(destino).nombre
                  << " | Distancia: " << std::fixed << std::setprecision(1) << ruta.distanciaTotal << " km"
                  << " | Nodos: ";
        for (size_t i = 0; i < ruta.secuenciaNodos.size(); ++i) {
            std::cout << ruta.secuenciaNodos[i] << (i + 1 < ruta.secuenciaNodos.size() ? " -> " : "");
        }
        std::cout << "\n";
    }

    std::cout << "\n[INFO] Abriendo ventana grafica interactiva con Raylib...\n";

    // 4. Inicializar y lanzar el visualizador interactivo 2D
    Visualizador app(grafoCiudad, 1120, 720, "Sistema de Delivery - Optimizador Dijkstra (Raylib)");
    app.ejecutar();

    std::cout << "[INFO] Programa finalizado correctamente.\n";
    return 0;
}
