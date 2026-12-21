% CAMBIAR_UMBRAL_TC20  Le cambia al TC-20 el umbral de alarma por Modbus.
%
% Usa la funcion 06 (escribir un casillero de configuracion). El TC-20
% acepta valores entre 0,10 A y 25,00 A. Al recibirlo pasa 2 segundos por el
% estado CONFIGURACION y muestra el valor nuevo en la pantalla.

puerto    = "COM7";     % puerto del adaptador
direccion = 1;          % numero del TC-20 en la red
velocidad = 9600;

umbral_en_amperes = 10.00;      % <-- valor a cargar

valor  = round(umbral_en_amperes * 100);          % el TC-20 lo guarda x 100
cuerpo = uint8([direccion, 6, 0, 0, floor(valor / 256), mod(valor, 256)]);
pregunta = [cuerpo, bytes_de_control(cuerpo)];

s = serialport(puerto, velocidad, "Timeout", 1);
flush(s);
write(s, pregunta, "uint8");

comienzo = tic;
while s.NumBytesAvailable < 8 && toc(comienzo) < 1
    pause(0.01);
end
disponibles = s.NumBytesAvailable;

fprintf("\n    pregunta:  %s\n", en_hexadecimal(pregunta));
if disponibles == 0
    fprintf("  Sin respuesta.\n\n");
else
    respuesta = read(s, disponibles, "uint8");
    fprintf("    respuesta: %s\n", en_hexadecimal(respuesta));
    if isequal(uint8(respuesta(:)'), pregunta)
        fprintf("  Umbral cambiado a %s A.\n\n", strrep(sprintf("%.2f", umbral_en_amperes), ".", ","));
    elseif respuesta(2) >= 128
        fprintf("  El TC-20 no acepto el valor (motivo %d).\n\n", respuesta(3));
    else
        fprintf("  Respuesta inesperada.\n\n");
    end
end

clear s     % suelta el puerto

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
