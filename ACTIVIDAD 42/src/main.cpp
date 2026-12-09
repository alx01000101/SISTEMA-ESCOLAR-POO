#include "Servidor.h"

int main() {
    Servidor servidor(8080, "public", "data/sistema.db");
    servidor.iniciar();
    return 0;
}
