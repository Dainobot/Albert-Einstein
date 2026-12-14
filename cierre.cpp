#include "buffet.h"
#include <iostream>
#include <cstdio>
using namespace std;

struct Fecha {
    int dia;
    int mes;
    int anio;
};

// Avanza exactamente 1 dia real en el calendario
void avanzarUnDia(Fecha& f);
bool aparearArchivos(const char* rutaBase, const char* rutaNuevoDiario, const char* rutaSalida);

int main() {
    Fecha fecha;
    const char nombreTempBase[] = "datos/temporal_base.dat";
    const char nombreTempSalida[] = "datos/temporal_salida.dat";

    cout << "Decime la fecha del lunes (dia mes anio): ";
    cin >> fecha.dia >> fecha.mes >> fecha.anio;

    // Calcular numero de semana (restar 7 hasta que sea <= 0)
    int numSemana = 1;
    int tempDia = fecha.dia;
    while (tempDia - 7 > 0) {
        numSemana++;
        tempDia -= 7;
    }

    // Nombre semanal: "datos/comandas_semana_sX-MM.dat"
    char nombreSemanal[] = "datos/comandas_semana_s0-00.dat";
    nombreSemanal[23] = numSemana + '0';
    nombreSemanal[25] = fecha.mes / 10 + '0';
    nombreSemanal[26] = fecha.mes % 10 + '0';
    int archivosProcesados = 0;

    // 7 vueltas exactas: lunes (0) a domingo (6). Nunca se pasa a la semana siguiente.
    for (int i = 0; i < 7; i++) {
        // Nombre diario: "datos/comandas_DD-MM-AAAA.dat"
        char nombreDiario[] = "datos/comandas_00-00-0000.dat";
        nombreDiario[15] = fecha.dia / 10 + '0';
        nombreDiario[16] = fecha.dia % 10 + '0';
        nombreDiario[18] = fecha.mes / 10 + '0';
        nombreDiario[19] = fecha.mes % 10 + '0';
        nombreDiario[21] = fecha.anio / 1000 + '0';
        nombreDiario[22] = fecha.anio / 100 % 10 + '0';
        nombreDiario[23] = fecha.anio / 10 % 10 + '0';
        nombreDiario[24] = fecha.anio % 10 + '0';

        FILE* testArch = fopen(nombreDiario, "rb");
        if (testArch != NULL) {
            fclose(testArch);

            if (archivosProcesados == 0) {
                FILE* archDiario = fopen(nombreDiario, "rb");
                FILE* archBase = fopen(nombreTempBase, "wb");

                Comanda reg;
                while (fread(&reg, sizeof(Comanda), 1, archDiario) == 1) {
                    fwrite(&reg, sizeof(Comanda), 1, archBase);
                }

                fclose(archDiario);
                fclose(archBase);

                archivosProcesados++;
                cout << "-> Archivo " << nombreDiario << " establecido como base inicial." << endl;
            } else {
                cout << "-> Apareando " << nombreDiario << " con el acumulado semanal..." << endl;

                if (aparearArchivos(nombreTempBase, nombreDiario, nombreTempSalida)) {
                    remove(nombreTempBase);
                    rename(nombreTempSalida, nombreTempBase);
                    archivosProcesados++;
                    cout << "-> Archivo " << nombreDiario << " integrado correctamente de forma ordenada." << endl;
                } else {
                    cout << "[ERROR] Fallo el procesamiento del archivo " << nombreDiario << "." << endl;
                }
            }
        } else {
            cout << "[AVISO] Sin actividad: no existe " << nombreDiario << endl;
        }

        avanzarUnDia(fecha);
    }

    if (archivosProcesados > 0) {
        remove(nombreSemanal);
        if (rename(nombreTempBase, nombreSemanal) == 0) {
            cout << "\nProceso terminado con exito! Se genero '" << nombreSemanal
                 << "' con " << archivosProcesados << " dias trabajados." << endl;
        } else {
            cout << "\n[ERROR] No se pudo renombrar el archivo final a " << nombreSemanal << endl;
        }
    } else {
        cout << "\nNo se encontraron archivos para esa semana." << endl;
        remove(nombreTempBase);
    }

    return 0;
}

bool aparearArchivos(const char* rutaBase, const char* rutaNuevoDiario, const char* rutaSalida) {
    FILE* archBase = fopen(rutaBase, "rb");
    FILE* archDiario = fopen(rutaNuevoDiario, "rb");
    FILE* archSalida = fopen(rutaSalida, "wb");

    if (archBase == NULL || archDiario == NULL || archSalida == NULL) {
        if (archBase) fclose(archBase);
        if (archDiario) fclose(archDiario);
        if (archSalida) fclose(archSalida);
        return false;
    }

    Comanda regBase, regDiario;
    bool tieneBase = (fread(&regBase, sizeof(Comanda), 1, archBase) == 1);
    bool tieneDiario = (fread(&regDiario, sizeof(Comanda), 1, archDiario) == 1);

    while (tieneBase && tieneDiario) {
        if (regBase.idMozo <= regDiario.idMozo) {
            fwrite(&regBase, sizeof(Comanda), 1, archSalida);
            tieneBase = (fread(&regBase, sizeof(Comanda), 1, archBase) == 1);
        } else {
            fwrite(&regDiario, sizeof(Comanda), 1, archSalida);
            tieneDiario = (fread(&regDiario, sizeof(Comanda), 1, archDiario) == 1);
        }
    }

    while (tieneBase) {
        fwrite(&regBase, sizeof(Comanda), 1, archSalida);
        tieneBase = (fread(&regBase, sizeof(Comanda), 1, archBase) == 1);
    }

    while (tieneDiario) {
        fwrite(&regDiario, sizeof(Comanda), 1, archSalida);
        tieneDiario = (fread(&regDiario, sizeof(Comanda), 1, archDiario) == 1);
    }

    fclose(archBase);
    fclose(archDiario);
    fclose(archSalida);

    return true;
}

void avanzarUnDia(Fecha& f) {
    int maxDias = 31;
    if (f.mes == 4 || f.mes == 6 || f.mes == 9 || f.mes == 11) {
        maxDias = 30;
    } else if (f.mes == 2) {
        bool bisiesto = (f.anio % 4 == 0 && f.anio % 100 != 0) || (f.anio % 400 == 0);
        maxDias = bisiesto ? 29 : 28;
    }

    f.dia++;
    if (f.dia > maxDias) {
        f.dia = 1;
        f.mes++;
        if (f.mes > 12) {
            f.mes = 1;
            f.anio++;
        }
    }
}
