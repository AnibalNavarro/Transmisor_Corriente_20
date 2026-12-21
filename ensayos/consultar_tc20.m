% CONSULTAR_TC20  Le pregunta al TC-20 por Modbus y muestra lo que contesta.
%
% La computadora hace de equipo principal de la red: manda una pregunta y
% el TC-20 la contesta. No usa ninguna caja de herramientas de MATLAB.
%
% Antes de ejecutar: revisar el numero de puerto (Administrador de
% dispositivos > Puertos) y que ningun otro programa lo tenga abierto.

puerto    = "COM7";     % puerto del adaptador
direccion = 1;          % numero del TC-20 en la red (MODBUS_DIRECCION)
velocidad = 9600;       % MODBUS_VELOCIDAD_BAUDIOS

s = serialport(puerto, velocidad, "Timeout", 1);

fprintf("\nTC-20 en %s, direccion %d\n", puerto, direccion);

% ---- Tabla de MEDICIONES (funcion 04): 9 casilleros desde el 0 ----
estados = ["INICIO", "AUTODIAGNOSTICO", "MEDICION", "ALARMA", "CONFIGURACION", "FALLA"];
fallas  = ["ninguna", "referencia de 1,65 V fuera de rango", ...
           "senal fuera del rango del ADC", "bloque de muestras sin procesar"];

[m, problema] = leer_tabla(s, direccion, 4, 0, 9);
if problema ~= ""
    fprintf("  Mediciones: %s\n", problema);
else
    fprintf("  Corriente:           %s A\n",       con_coma(m(1) / 100, 2));
    fprintf("  Estado:              %d (%s)\n",    m(2), nombre(estados, m(2)));
    fprintf("  Falla:               %d (%s)\n",    m(3), nombre(fallas, m(3)));
    fprintf("  Alarma:              %s\n",         si_o_no(m(4)));
    fprintf("  Nivel medio:         %d cuentas\n", m(5));
    fprintf("  Valor eficaz:        %s cuentas\n", con_coma(m(6) / 10, 1));
    fprintf("  Demora del calculo:  %d us\n",      m(7));
    fprintf("  Bloques perdidos:    %d\n",         m(8));
    fprintf("  Version:             %s\n",         con_coma(m(9) / 100, 2));
end

% ---- Tabla de CONFIGURACION (funcion 03): 1 casillero desde el 0 ----
[c, problema] = leer_tabla(s, direccion, 3, 0, 1);
if problema ~= ""
    fprintf("  Configuracion: %s\n", problema);
else
    fprintf("  Umbral de alarma:    %s A\n", con_coma(c(1) / 100, 2));
end
fprintf("\n");

clear s     % suelta el puerto

% =========================================================================
% Funciones
% =========================================================================

function [valores, problema] = leer_tabla(s, direccion, funcion, primera, cuantos)
    % Arma la pregunta, la manda, espera la respuesta y la revisa.
    valores  = [];
    problema = "";

    cuerpo   = uint8([direccion, funcion, ...
                      floor(primera / 256), mod(primera, 256), ...
                      floor(cuantos / 256), mod(cuantos, 256)]);
    pregunta = [cuerpo, bytes_de_control(cuerpo)];

    flush(s);
    write(s, pregunta, "uint8");

    % Respuesta esperada: direccion, funcion, cantidad, datos y 2 de control.
    esperados = 5 + 2 * cuantos;
    comienzo  = tic;
    while s.NumBytesAvailable < esperados && toc(comienzo) < 1
        pause(0.01);
    end

    disponibles = s.NumBytesAvailable;
    if disponibles == 0
        problema = "sin respuesta";
        return
    end

    respuesta = read(s, disponibles, "uint8");

    fprintf("    pregunta:  %s\n", en_hexadecimal(pregunta));
    fprintf("    respuesta: %s\n", en_hexadecimal(respuesta));

    if numel(respuesta) < 5 || ~isequal(uint8(respuesta(end-1:end)), bytes_de_control(respuesta(1:end-2)))
        problema = "la respuesta llego danada (el control no coincide)";
        return
    end

    if respuesta(2) >= 128
        problema = sprintf("el TC-20 contesto que no puede (motivo %d)", respuesta(3));
        return
    end

    % Cada casillero son 2 bytes: primero el alto, despues el bajo.
    datos   = double(respuesta(4:end-2));
    valores = datos(1:2:end) * 256 + datos(2:2:end);
end

function bytes = bytes_de_control(mensaje)
    % Control de errores de Modbus (CRC-16). Devuelve [bajo, alto].
    control = uint16(65535);
    for k = 1:numel(mensaje)
        control = bitxor(control, uint16(mensaje(k)));
        for bit = 1:8
            if bitand(control, 1)
                control = bitxor(bitshift(control, -1), uint16(40961));   % 0xA001
            else
                control = bitshift(control, -1);
            end
        end
    end
    bytes = uint8([bitand(control, 255), bitshift(control, -8)]);
end

function texto = en_hexadecimal(bytes)
    texto = strjoin(compose("%02X", double(bytes(:)')), " ");
end

function texto = con_coma(valor, decimales)
    texto = strrep(sprintf("%.*f", decimales, valor), ".", ",");
end

function texto = nombre(lista, numero)
    % Devuelve el nombre que corresponde al numero (el 0 es el primero).
    if numero + 1 <= numel(lista)
        texto = lista(numero + 1);
    else
        texto = "desconocido";
    end
end

function texto = si_o_no(valor)
    if valor ~= 0
        texto = "SI";
    else
        texto = "no";
    end
end
