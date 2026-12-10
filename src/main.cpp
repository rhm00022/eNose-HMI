
#include <Arduino.h>
#include <SPI.h>
#include <bme68xLibrary.h>

// =========================================================
// SENSOR BME688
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
// CONFIGURACION DE INICIALIZACION Y RECUPERACION
// =========================================================

const uint32_t esperaArranqueMs = 3000;
const uint32_t intervaloReintentoMs = 2000;

const uint8_t maxErroresConsecutivos = 5;

// =========================================================
// VARIABLES DE CONTROL
// =========================================================

bool sensorDetectado = false;

uint8_t pasoActual = 0;
uint8_t erroresConsecutivos = 0;

uint32_t numeroCiclo = 1;
uint32_t tiempoInicio = 0;
uint32_t ultimoIntento = 0;
uint32_t intentosInicializacion = 0;

// =========================================================
// COMPROBACION DE ERRORES
// =========================================================

bool comprobarError()
{
    if (sensor.checkStatus() == BME68X_ERROR)
    {
        Serial.print("[ERROR] BME688: ");
        Serial.println(sensor.statusString());

        return true;
    }

    return false;
}

// =========================================================
// INICIALIZACION DEL BUS SPI
// =========================================================

void inicializarSPI()
{
    pinMode(PIN_CS, OUTPUT);
    digitalWrite(PIN_CS, HIGH);

    SPI.begin(
        PIN_SCK,
        PIN_MISO,
        PIN_MOSI,
        PIN_CS
    );

    Serial.println("[OK] Bus SPI inicializado");
}

// =========================================================
// INICIALIZACION DEL SENSOR
// =========================================================

bool inicializarSensor()
{
    intentosInicializacion++;

    Serial.println();
    Serial.print("[INFO] Inicializando BME688. Intento: ");
    Serial.println(intentosInicializacion);

    digitalWrite(PIN_CS, HIGH);

    delay(100);

    sensor.begin(PIN_CS, SPI);

    if (comprobarError())
    {
        return false;
    }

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

    sensor.setFilter(BME68X_FILTER_SIZE_3);

    if (comprobarError())
    {
        return false;
    }

    erroresConsecutivos = 0;
    pasoActual = 0;

    Serial.println("[OK] BME688 inicializado correctamente");

    return true;
}

// =========================================================
// GESTION DE LA INICIALIZACION AUTOMATICA
// =========================================================

void gestionarInicializacion()
{
    if (sensorDetectado)
    {
        return;
    }

    uint32_t ahora = millis();

    if (intentosInicializacion > 0 &&
        ahora - ultimoIntento < intervaloReintentoMs)
    {
        return;
    }

    sensorDetectado = inicializarSensor();

    ultimoIntento = millis();

    if (sensorDetectado)
    {
        Serial.println("[OK] Iniciando adquisicion de datos");
        Serial.println();
    }
    else
    {
        Serial.println("[ERROR] No se pudo inicializar BME688");
        Serial.println("[INFO] Nuevo intento en 2 segundos");
    }
}

// =========================================================
// RECUPERACION ANTE ERRORES
// =========================================================

void registrarErrorLectura()
{
    erroresConsecutivos++;

    Serial.print("[AVISO] Errores consecutivos: ");
    Serial.print(erroresConsecutivos);
    Serial.print("/");
    Serial.println(maxErroresConsecutivos);

    if (erroresConsecutivos >= maxErroresConsecutivos)
    {
        Serial.println();
        Serial.println("[ERROR] Fallos consecutivos de lectura");
        Serial.println("[INFO] Reinicializando BME688...");

        sensorDetectado = false;

        erroresConsecutivos = 0;
        intentosInicializacion = 0;

        pasoActual = 0;
        numeroCiclo++;

        digitalWrite(PIN_CS, HIGH);
    }
}

// =========================================================
// MEDICION DEL SENSOR
// =========================================================

bool medirSensor()
{
    uint16_t temperaturaObjetivo =
        temperaturas[pasoActual];

    // Configurar calentador interno

    sensor.setHeaterProf(
        temperaturaObjetivo,
        calentamientoMs
    );

    if (comprobarError())
    {
        return false;
    }

    // Iniciar medicion en modo forzado

    sensor.setOpMode(BME68X_FORCED_MODE);

    if (comprobarError())
    {
        return false;
    }

    // Esperar a que termine la medicion

    uint32_t esperaMs =
        (sensor.getMeasDur(BME68X_FORCED_MODE)
        + 999UL) / 1000UL
        + calentamientoMs
        + 10UL;

    delay(esperaMs);

    // Recuperar datos

    uint8_t disponibles = sensor.fetchData();

    if (comprobarError())
    {
        return false;
    }

    if (disponibles == 0)
    {
        Serial.println("[AVISO] No hay datos disponibles");

        return false;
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
        Serial.println("[AVISO] Datos no actualizados");

        return false;
    }

    // =====================================================
    // CONVERSION DE MAGNITUDES
    // =====================================================

    float temperatura = datos.temperature;

    float humedad = datos.humidity;

    // Pa -> hPa
    float presion = datos.pressure / 100.0f;

    // Ohmios -> kiloohmios
    float resistenciaGas = NAN;

    if (calentadorEstable && gasValido)
    {
        resistenciaGas =
            datos.gas_resistance / 1000.0f;
    }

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
    Serial.print(
        calentadorEstable ? "OK" : "NO ESTABLE"
    );

    Serial.print(" | Gas: ");
    Serial.println(
        gasValido ? "OK" : "ERROR"
    );

    return true;
}

// =========================================================
// SETUP
// =========================================================

void setup()
{
    Serial.begin(115200);

    // Esperar a que se estabilice la alimentacion

    delay(esperaArranqueMs);

    Serial.println();
    Serial.println("======================================");
    Serial.println("              eNose V1");
    Serial.println("======================================");
    Serial.println("Placa: Arduino Nano ESP32");
    Serial.println("Sensor: BME688");
    Serial.println("Comunicacion: SPI");
    Serial.println("Numero de sensores: 1");
    Serial.println("Inicializacion automatica: ON");
    Serial.println("Recuperacion automatica: ON");
    Serial.println("--------------------------------------");
    Serial.println("CS:   D8");
    Serial.println("SCK:  D12");
    Serial.println("MOSI: D11");
    Serial.println("MISO: D10");
    Serial.println("======================================");

    inicializarSPI();

    tiempoInicio = millis();

    gestionarInicializacion();
}

// =========================================================
// LOOP PRINCIPAL
// =========================================================

void loop()
{
    // Intentar recuperar el sensor si no esta disponible

    if (!sensorDetectado)
    {
        gestionarInicializacion();

        delay(10);

        return;
    }

    // Realizar medicion

    bool lecturaCorrecta = medirSensor();

    if (!lecturaCorrecta)
    {
        registrarErrorLectura();

        delay(100);

        return;
    }

    // Reiniciar contador tras una lectura correcta

    erroresConsecutivos = 0;

    // Avanzar al siguiente paso termico

    pasoActual++;

    if (pasoActual >= numeroPasos)
    {
        Serial.println();

        Serial.print("========== FIN DEL CICLO ");
        Serial.print(numeroCiclo);
        Serial.println(" ==========");

        Serial.println();

        pasoActual = 0;
        numeroCiclo++;

        delay(pausaCicloMs);
    }
}
