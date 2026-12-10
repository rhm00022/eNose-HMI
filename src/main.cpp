
#include <Arduino.h>
#include <SPI.h>
#include <bme68xLibrary.h>

// =========================================================
// CONFIGURACION DEL SENSOR BME688
// =========================================================

Bme68x sensor;

// Conexionado Arduino Nano ESP32
const uint8_t PIN_CS   = D8;
const uint8_t PIN_SCK  = D12;
const uint8_t PIN_MOSI = D11;
const uint8_t PIN_MISO = D10;

// =========================================================
// CONFIGURACION DEL PERFIL TERMICO
// =========================================================

const uint16_t temperaturas[] = {
    200, 250, 300, 350, 300, 250, 200
};

const uint8_t numeroPasos =
    sizeof(temperaturas) / sizeof(temperaturas[0]);

const uint16_t calentamientoMs = 150;
const uint16_t pausaCicloMs = 2000;

// =========================================================
// VARIABLES DE CONTROL
// =========================================================

bool sensorDetectado = false;

uint8_t pasoActual = 0;
uint32_t numeroCiclo = 1;
uint32_t tiempoInicio = 0;

// =========================================================
// COMPROBACION DE ERRORES
// =========================================================

bool comprobarError()
{
    if (sensor.checkStatus() == BME68X_ERROR)
    {
        Serial.print("ERROR BME688: ");
        Serial.println(sensor.statusString());

        return true;
    }

    return false;
}

// =========================================================
// INICIALIZACION DEL SENSOR
// =========================================================

bool inicializarSensor()
{
    // Deseleccionar sensor
    pinMode(PIN_CS, OUTPUT);
    digitalWrite(PIN_CS, HIGH);

    // Inicializar bus SPI con pines personalizados
    SPI.begin(
        PIN_SCK,
        PIN_MISO,
        PIN_MOSI,
        PIN_CS
    );

    // Inicializar BME688
    sensor.begin(PIN_CS, SPI);

    if (comprobarError())
    {
        return false;
    }

    // Configuracion de sobremuestreo
    // Temperatura: 8X
    // Presion:     4X
    // Humedad:     2X

    sensor.setTPH(
        BME68X_OS_8X,
        BME68X_OS_4X,
        BME68X_OS_2X
    );

    if (comprobarError())
    {
        return false;
    }

    // Configuracion del filtro interno
    sensor.setFilter(BME68X_FILTER_SIZE_3);

    if (comprobarError())
    {
        return false;
    }

    return true;
}

// =========================================================
// MEDICION DEL SENSOR
// =========================================================

void medirSensor()
{
    // Obtener temperatura objetivo del paso actual
    uint16_t temperaturaObjetivo =
        temperaturas[pasoActual];

    // Configurar calentador interno
    sensor.setHeaterProf(
        temperaturaObjetivo,
        calentamientoMs
    );

    if (comprobarError())
    {
        return;
    }

    // Iniciar medicion en modo forzado
    sensor.setOpMode(BME68X_FORCED_MODE);

    if (comprobarError())
    {
        return;
    }

    // Calcular tiempo necesario para la medicion
    uint32_t esperaMs =
        (sensor.getMeasDur(BME68X_FORCED_MODE)
        + 999UL) / 1000UL
        + calentamientoMs
        + 10UL;

    delay(esperaMs);

    // Recuperar datos del BME688
    uint8_t disponibles = sensor.fetchData();

    if (comprobarError())
    {
        return;
    }

    if (disponibles == 0)
    {
        Serial.println("AVISO: No hay datos disponibles");
        return;
    }

    bme68xData datos = {};

    sensor.getData(datos);

    // =====================================================
    // VALIDACION DE LOS DATOS
    // =====================================================

    bool datosNuevos =
        (datos.status & BME68X_NEW_DATA_MSK) != 0;

    bool calentadorEstable =
        (datos.status & BME68X_HEAT_STAB_MSK) != 0;

    bool gasValido =
        (datos.status & BME68X_GASM_VALID_MSK) != 0;

    if (!datosNuevos)
    {
        Serial.println("AVISO: Datos no actualizados");
        return;
    }

    // =====================================================
    // OBTENCION DE LAS MAGNITUDES
    // =====================================================

    float temperatura = datos.temperature;

    float humedad = datos.humidity;

    // Conversion de Pa a hPa
    float presion = datos.pressure / 100.0f;

    // Conversion de ohmios a kiloohmios
    float resistenciaGas = NAN;

    if (calentadorEstable && gasValido)
    {
        resistenciaGas =
            datos.gas_resistance / 1000.0f;
    }

    // Tiempo transcurrido desde el inicio
    float tiempo =
        (millis() - tiempoInicio) / 1000.0f;

    // =====================================================
    // VISUALIZACION POR MONITOR SERIE
    // =====================================================

    Serial.print("Tiempo: ");
    Serial.print(tiempo, 3);
    Serial.print(" s");

    Serial.print(" | Ciclo: ");
    Serial.print(numeroCiclo);

    Serial.print(" | Paso: ");
    Serial.print(pasoActual);

    Serial.print(" | Calentador: ");
    Serial.print(temperaturaObjetivo);
    Serial.print(" C");

    Serial.print(" | Temp: ");
    Serial.print(temperatura, 2);
    Serial.print(" C");

    Serial.print(" | Hum: ");
    Serial.print(humedad, 2);
    Serial.print(" %");

    Serial.print(" | Pres: ");
    Serial.print(presion, 2);
    Serial.print(" hPa");

    Serial.print(" | Gas: ");

    if (calentadorEstable && gasValido)
    {
        Serial.print(resistenciaGas, 2);
        Serial.print(" kOhm");
    }
    else
    {
        Serial.print("NO VALIDO");
    }

    Serial.print(" | Heater: ");
    Serial.print(calentadorEstable ? "OK" : "NO ESTABLE");

    Serial.print(" | Gas: ");
    Serial.println(gasValido ? "OK" : "ERROR");
}

// =========================================================
// SETUP
// =========================================================

void setup()
{
    Serial.begin(115200);

    delay(2000);

    Serial.println();
    Serial.println("======================================");
    Serial.println("              eNose V1");
    Serial.println("======================================");
    Serial.println("Placa: Arduino Nano ESP32");
    Serial.println("Sensor: BME688");
    Serial.println("Comunicacion: SPI");
    Serial.println("Numero de sensores: 1");
    Serial.println("--------------------------------------");
    Serial.println("CS:   D8");
    Serial.println("SCK:  D12");
    Serial.println("MOSI: D11");
    Serial.println("MISO: D10");
    Serial.println("======================================");

    Serial.println("Inicializando BME688...");

    sensorDetectado = inicializarSensor();

    if (!sensorDetectado)
    {
        Serial.println("ERROR: BME688 no detectado");
        Serial.println("Comprueba el conexionado");

        return;
    }

    Serial.println("BME688 inicializado correctamente");
    Serial.println("Iniciando adquisicion de datos...");
    Serial.println();

    tiempoInicio = millis();
}

// =========================================================
// LOOP PRINCIPAL
// =========================================================

void loop()
{
    if (!sensorDetectado)
    {
        delay(1000);
        return;
    }

    // Realizar medicion
    medirSensor();

    // Avanzar al siguiente paso termico
    pasoActual++;

    // Comprobar si ha terminado el ciclo
    if (pasoActual >= numeroPasos)
    {
        Serial.println();
        Serial.print("========== FIN DEL CICLO ");
        Serial.print(numeroCiclo);
        Serial.println(" ==========");
        Serial.println();

        pasoActual = 0;
        numeroCiclo++;

        // Pausa entre ciclos termicos
        delay(pausaCicloMs);
    }
}
