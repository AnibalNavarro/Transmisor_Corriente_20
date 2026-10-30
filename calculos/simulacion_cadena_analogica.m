%% TC-20 - Simulacion de la cadena analogica y del calculo de RMS
%
% QUE HACE ESTE SCRIPT (la logica "en grande")
%   Reproduce, paso por paso, el camino que recorre la corriente medida:
%
%     1) CARGA      Se genera la corriente que circula por el conductor
%                   (la que queremos medir), para distintos casos de prueba.
%     2) PINZA      El SCT-013-000 la divide por 2000 (100 A -> 50 mA).
%     3) Rb         La resistencia de carga convierte esa corriente en tension,
%                   montada sobre la referencia de 1,65 V del divisor.
%     4) FILTRO     El Sallen-Key de 2do orden (antisolapamiento) se simula como
%                   circuito continuo, con un paso de tiempo muy fino (400 kHz).
%     5) ADC        Cada 125 us (8 kHz) se toma una muestra, se le suma el ruido
%                   propio del ADC (ENOB = 10 bits) y se cuantiza a 12 bits.
%     6) FIRMWARE   Igual que en el micro: se quita la continua con un IIR
%                   (alfa = 2^-10), se elevan al cuadrado las muestras, se
%                   promedian 1600 (10 ciclos = 200 ms), raiz cuadrada y escalado.
%     7) RESULTADO  Se compara la corriente medida con la verdadera.
%
% QUE CASOS SE PRUEBAN
%   Caso 1: 20 A senoidal pura         -> tensiones en cada punto del circuito
%   Caso 2: barrido de 0,2 A a 26 A    -> error de medicion y punto de saturacion
%   Caso 3: carga no lineal (fuente conmutada, factor de cresta ~2,7)
%   Caso 4: la red no esta exactamente en 50 Hz (49 a 51 Hz)
%
% COMO SE USA
%   Abrir en MATLAB y apretar "Run" (F5). No necesita toolboxes.
%   Los parametros estan todos juntos en la seccion "PARAMETROS": si cambia un
%   componente, se cambia ahi, igual que en dimensionamiento.py.
%
% Colores elegidos para verse bien con el tema oscuro de MATLAB (nada negro
% ni oscuro); el amarillo se reserva para las referencias (limites, 1,65 V).

clear; clc; close all;

%% PARAMETROS ------------------------------------------------------------
p.N      = 2000;      % relacion de la pinza SCT-013-000 (100 A / 50 mA)
p.Rb     = 100;       % resistencia de carga [ohm]
p.VDD    = 3.3;       % alimentacion y referencia del ADC [V]
% Divisor de 1,65 V con una resistencia 1 % alta, para que la referencia real
% NO sea exactamente la mitad: asi se ve que el firmware la corrige solo.
p.R1     = 10e3;      % divisor, resistencia superior [ohm]
p.R2     = 10e3*1.01; % divisor, resistencia inferior [ohm]
p.Voff   = p.VDD*p.R2/(p.R1 + p.R2);

% Filtro Sallen-Key de ganancia unitaria (valores adoptados)
p.R3 = 10e3;  p.R4 = 10e3;    % [ohm]
p.C1 = 22e-9;                 % capacitor de realimentacion (a la salida) [F]
p.C2 = 10e-9;                 % capacitor a masa (entrada no inversora) [F]

% Salida del MCP6002 (rail-to-rail): no llega exactamente a los rieles
p.Vsal_min = 0.025;  p.Vsal_max = p.VDD - 0.025;   % [V]

% ADC del STM32F411
p.bits   = 12;
p.ENOB   = 10;        % bits efectivos estimados (a verificar en el ensayo)
p.fs     = 8000;      % frecuencia de muestreo [Hz]
p.f_fino = 400e3;     % paso fino para simular el circuito continuo [Hz]

% Firmware
p.M      = 1600;      % muestras por ventana (10 ciclos de 50 Hz = 200 ms)
p.alfa   = 2^-10;     % filtro de continua (fc = 1,24 Hz)
p.beta   = 0.3;       % suavizado de la salida

p.T_sim  = 1.6;       % tiempo simulado por caso [s] (se descarta el 1er segundo)

rng(1);               % ruido repetible: siempre da los mismos numeros

% Colores (claros, para fondo oscuro)
col.cian     = [0.30 0.80 1.00];
col.naranja  = [1.00 0.60 0.20];
col.verde    = [0.45 0.90 0.45];
col.magenta  = [1.00 0.45 0.85];
col.amarillo = [1.00 0.90 0.20];   % solo referencias

%% RESULTADOS DEL DIMENSIONAMIENTO (para tener los numeros a mano) -------
LSB   = p.VDD/2^p.bits;                         % paso del ADC [V]
sens  = p.Rb/p.N;                               % sensibilidad [V por A]
I_sat = (p.Voff - p.Vsal_min)/(sens*sqrt(2));   % senoidal que llega al riel
f0    = 1/(2*pi*sqrt(p.R3*p.R4*p.C1*p.C2));
Q     = sqrt(p.R3*p.R4*p.C1*p.C2)/(p.C2*(p.R3 + p.R4));

fprintf('=== TC-20: simulacion de la cadena analogica ===\n');
fprintf('Referencia real del divisor     : %.4f V (ideal 1,6500 V)\n', p.Voff);
fprintf('Sensibilidad                    : %.1f mV por A\n', sens*1e3);
fprintf('Paso del ADC (1 LSB)            : %.1f uV = %.1f mA\n', LSB*1e6, LSB/sens*1e3);
fprintf('Senoidal que satura             : %.1f A rms\n', I_sat);
fprintf('Filtro Sallen-Key               : f0 = %.0f Hz, Q = %.3f\n\n', f0, Q);

%% CASO 1: 20 A senoidal pura --------------------------------------------
corriente = @(t) 20*sqrt(2)*sin(2*pi*50*t);
r1 = simular_cadena(corriente, p);
fprintf('CASO 1 - 20 A senoidal\n');
fprintf('  tension en Rb      : %.3f V a %.3f V\n', min(r1.v_rb), max(r1.v_rb));
fprintf('  tension en el ADC  : %.3f V a %.3f V\n', min(r1.v_adc), max(r1.v_adc));
fprintf('  codigos usados     : %d a %d (%.1f %% del rango)\n', ...
        min(r1.codigo), max(r1.codigo), (max(r1.codigo)-min(r1.codigo))/2^p.bits*100);
fprintf('  corriente medida   : %.3f A  (error %+.3f %%)\n\n', ...
        r1.I_final, (r1.I_final/20 - 1)*100);

figure('Name','Caso 1 - Tensiones con 20 A','NumberTitle','off');
ver = r1.t_fino >= 1.0 & r1.t_fino < 1.04;        % dos ciclos, ya estabilizado
plot((r1.t_fino(ver)-1)*1e3, r1.v_rb(ver), 'Color', col.cian, 'LineWidth', 1.5); hold on;
plot((r1.t_fino(ver)-1)*1e3, r1.v_adc(ver), '--', 'Color', col.naranja, 'LineWidth', 1.5);
mu = r1.t_muestra >= 1.0 & r1.t_muestra < 1.04;
plot((r1.t_muestra(mu)-1)*1e3, r1.codigo(mu)*LSB, '.', 'Color', col.verde, 'MarkerSize', 6);
yline(0, '-', '0 V', 'Color', col.amarillo);
yline(p.VDD, '-', '3,3 V', 'Color', col.amarillo);
yline(p.Voff, ':', 'referencia', 'Color', col.amarillo);
grid on; ylim([-0.2 3.5]);
xlabel('tiempo [ms]'); ylabel('tension [V]');
title('20 A senoidal: tension en Rb, a la salida del filtro y muestras del ADC');
legend('en Rb (entrada del filtro)', 'a la entrada del ADC', 'muestras (8 kHz)', ...
       'Location', 'southoutside', 'Orientation', 'horizontal');

%% RESPUESTA EN FRECUENCIA DEL FILTRO ------------------------------------
f  = logspace(1, 5, 600);
s  = 1j*2*pi*f;
H  = 1 ./ (s.^2*p.R3*p.R4*p.C1*p.C2 + s*p.C2*(p.R3 + p.R4) + 1);
H_dB = @(fx) 20*log10(abs(1 ./ ((1j*2*pi*fx).^2*p.R3*p.R4*p.C1*p.C2 + ...
                                1j*2*pi*fx*p.C2*(p.R3 + p.R4) + 1)));
fprintf('FILTRO SALLEN-KEY\n');
fprintf('  a 50 Hz (fundamental)   : %+.3f dB\n', H_dB(50));
fprintf('  a 1000 Hz (20a armonica): %+.2f dB\n', H_dB(1000));
fprintf('  a 4000 Hz (Nyquist)     : %+.2f dB\n', H_dB(4000));
fprintf('  a 7950 Hz (se pliega sobre 50 Hz): %+.2f dB\n\n', H_dB(7950));

figure('Name','Filtro antisolapamiento','NumberTitle','off');
semilogx(f, 20*log10(abs(H)), 'Color', col.cian, 'LineWidth', 1.8); hold on;
xline(50,   ':', '50 Hz',   'Color', col.amarillo);
xline(1000, ':', '20a arm.', 'Color', col.amarillo);
xline(p.fs/2, '-', 'Nyquist 4 kHz', 'Color', col.amarillo);
plot([50 1000 p.fs/2], [H_dB(50) H_dB(1000) H_dB(p.fs/2)], 'o', ...
     'Color', col.naranja, 'MarkerFaceColor', col.naranja);
grid on; ylim([-60 5]);
xlabel('frecuencia [Hz]'); ylabel('|H| [dB]');
title(sprintf('Sallen-Key: f0 = %.0f Hz, Q = %.2f', f0, Q));

%% CASO 2: barrido de corriente (senoidal y carga no lineal) -------------
I_ensayo = [0.2 0.5 1 2 3 5 7.5 10 12.5 15 17.5 20 21 22 22.5 23 24 25 26];
err_sen  = zeros(size(I_ensayo));
err_nl   = zeros(size(I_ensayo));
for k = 1:numel(I_ensayo)
    Ik = I_ensayo(k);
    r = simular_cadena(@(t) Ik*sqrt(2)*sin(2*pi*50*t), p);
    err_sen(k) = (r.I_final/Ik - 1)*100;
    r = simular_cadena(@(t) Ik*onda_no_lineal(t), p);
    err_nl(k)  = (r.I_final/Ik - 1)*100;
end
fprintf('CASO 2 - Error de medicion\n');
fprintf('   I [A]   senoidal [%%]   no lineal [%%]\n');
for k = 1:numel(I_ensayo)
    fprintf('  %6.1f    %+9.3f      %+9.3f\n', I_ensayo(k), err_sen(k), err_nl(k));
end

%% CASO 3: carga no lineal (fuente conmutada) ----------------------------
t_aux = (0:1/p.f_fino:0.02-1/p.f_fino);
w     = onda_no_lineal(t_aux);
FC    = max(abs(w))/sqrt(mean(w.^2));
I_sat_nl = (p.Voff - p.Vsal_min)/(sens*FC);
fprintf('\nCASO 3 - Carga no lineal\n');
fprintf('  factor de cresta de la onda      : %.2f (senoidal = 1,41)\n', FC);
fprintf('  corriente rms que ya satura      : %.1f A\n\n', I_sat_nl);

figure('Name','Caso 2 y 3 - Error vs corriente','NumberTitle','off');
plot(I_ensayo, err_sen, '-o', 'Color', col.cian, 'LineWidth', 1.5, ...
     'MarkerFaceColor', col.cian); hold on;
plot(I_ensayo, err_nl, '-s', 'Color', col.magenta, 'LineWidth', 1.5, ...
     'MarkerFaceColor', col.magenta);
xline(I_sat,    ':', 'satura (senoidal)',  'Color', col.amarillo);
xline(I_sat_nl, ':', 'satura (no lineal)', 'Color', col.amarillo);
xline(20, '-', 'fondo de escala', 'Color', col.amarillo);
yline(1, '--', '+1 %', 'Color', col.amarillo);  yline(-1, '--', '-1 %', 'Color', col.amarillo);
grid on; ylim([-12 3]);
xlabel('corriente verdadera [A rms]'); ylabel('error de medicion [%]');
title('Error del transmisor (sin contar el error propio de la pinza)');
legend('senoidal pura', sprintf('fuente conmutada (FC = %.1f)', FC), ...
       'Location', 'southwest');

%% CASO 4: frecuencia de red distinta de 50 Hz ---------------------------
f_red = 49:0.1:51;
err_f = zeros(size(f_red));  rip_f = zeros(size(f_red));
for k = 1:numel(f_red)
    fk = f_red(k);
    r = simular_cadena(@(t) 10*sqrt(2)*sin(2*pi*fk*t + 0.3), p);
    e = (r.I_ventanas/10 - 1)*100;
    err_f(k) = max(abs(e));              % peor ventana individual
    rip_f(k) = abs(r.I_final/10 - 1)*100; % despues del suavizado beta
end
fprintf('CASO 4 - Frecuencia de red (10 A)\n');
fprintf('  peor error de una ventana a 49 Hz : %.3f %%\n', err_f(1));
fprintf('  peor error de una ventana a 50 Hz : %.3f %%\n', err_f(f_red==50));
fprintf('  peor error de una ventana a 51 Hz : %.3f %%\n', err_f(end));

figure('Name','Caso 4 - Frecuencia de red','NumberTitle','off');
plot(f_red, err_f, '-o', 'Color', col.naranja, 'LineWidth', 1.5, ...
     'MarkerFaceColor', col.naranja); hold on;
plot(f_red, rip_f, '-', 'Color', col.verde, 'LineWidth', 1.5);
xline(50, ':', '50 Hz', 'Color', col.amarillo);
grid on;
xlabel('frecuencia de la red [Hz]'); ylabel('|error| [%]');
title('Error por ventana que no abarca ciclos enteros (10 A)');
legend('peor ventana individual', 'ultimo valor publicado (con suavizado)', ...
       'Location', 'north');

%% =======================================================================
%  FUNCIONES
%  (en MATLAB las funciones locales de un script van siempre al final)
%  =======================================================================

function r = simular_cadena(corriente, p)
% Simula una corrida completa: de la corriente del conductor al valor
% que el firmware publicaria por Modbus.

    % --- 1 a 3: pinza y resistencia de carga ---------------------------
    h      = 1/p.f_fino;
    t      = 0:h:p.T_sim - h;
    i_sec  = corriente(t)/p.N;                 % corriente del secundario
    v_rb   = p.Voff + i_sec*p.Rb;              % tension sobre Rb + referencia

    % --- 4: filtro Sallen-Key como circuito continuo -------------------
    % Variables de estado: x1 = tension en C1, x2 = tension en C2 (= salida).
    % Nodo A (entre R3 y R4): (vin - vA)/R3 = (vA - vB)/R4 + C1 d(vC1)/dt
    % Nodo B (entrada +)    : (vA - vB)/R4  = C2 d(vC2)/dt
    A = [-(1/p.R3 + 1/p.R4)/p.C1, -1/(p.R3*p.C1);
          1/(p.R4*p.C2),            0           ];
    B = [1/(p.R3*p.C1); 0];
    Ad = expm(A*h);                    % discretizacion exacta (entrada
    Bd = A \ (Ad - eye(2)) * B;        % constante durante cada paso h)
    % La misma ecuacion escrita como filtro digital, para usar filter():
    b = [0, Bd(2), Ad(2,1)*Bd(1) - Ad(1,1)*Bd(2)];
    a = [1, -(Ad(1,1) + Ad(2,2)), Ad(1,1)*Ad(2,2) - Ad(1,2)*Ad(2,1)];
    % Se filtra solo la parte alterna (el filtro deja pasar la continua tal cual)
    v_fil = p.Voff + filter(b, a, v_rb - p.Voff);
    % Salida del operacional: no puede pasar de sus rieles
    v_adc = min(max(v_fil, p.Vsal_min), p.Vsal_max);

    % --- 5: ADC: una muestra cada 1/fs, ruido y cuantizacion -----------
    paso      = round(p.f_fino/p.fs);
    idx       = 1:paso:numel(t);
    v_mue     = v_adc(idx);
    LSB       = p.VDD/2^p.bits;
    % Ruido extra para que el total (cuantizacion + ruido) equivalga a ENOB:
    sigma_tot = LSB*2^(p.bits - p.ENOB)/sqrt(12);
    sigma_q   = LSB/sqrt(12);
    v_mue     = v_mue + sqrt(sigma_tot^2 - sigma_q^2)*randn(size(v_mue));
    codigo    = floor(v_mue/LSB);
    codigo    = min(max(codigo, 0), 2^p.bits - 1);

    % --- 6: firmware ----------------------------------------------------
    % Arranca suponiendo la referencia ideal (mitad de escala) y el filtro
    % de continua la va corrigiendo sola.
    continua = 2^(p.bits - 1);
    suma2 = 0;  n = 0;  I_suave = 0;  primera = true;
    I_ventanas = [];  t_ventanas = [];
    escala = LSB/p.Rb*p.N;                     % codigo rms -> A rms
    for k = 1:numel(codigo)
        continua = continua + p.alfa*(codigo(k) - continua);   % IIR de continua
        y        = codigo(k) - continua;                       % solo la alterna
        suma2    = suma2 + y*y;
        n        = n + 1;
        if n == p.M                                            % fin de ventana
            I = sqrt(suma2/p.M)*escala;
            if primera, I_suave = I; primera = false;
            else,       I_suave = I_suave + p.beta*(I - I_suave);
            end
            I_ventanas(end+1) = I;           %#ok<AGROW>
            t_ventanas(end+1) = t(idx(k));   %#ok<AGROW>
            suma2 = 0;  n = 0;
        end
    end

    % --- 7: resultados (solo ventanas despues del primer segundo) -----
    validas      = t_ventanas >= 1.0;
    r.t_fino     = t;
    r.v_rb       = v_rb;
    r.v_adc      = v_adc;
    r.t_muestra  = t(idx);
    r.codigo     = codigo;
    r.I_ventanas = I_ventanas(validas);
    r.I_final    = I_suave;
end

function w = onda_no_lineal(t)
% Corriente tipica de una fuente conmutada o un cargador (rectificador con
% capacitor): pulsos angostos en el pico de la tension. Normalizada a 1 A rms.
    w0 = 2*pi*50;
    w  = sin(w0*t) + 0.80*sin(3*w0*t + pi) + 0.55*sin(5*w0*t) ...
       + 0.30*sin(7*w0*t + pi) + 0.12*sin(9*w0*t);
    w  = w/sqrt((1 + 0.80^2 + 0.55^2 + 0.30^2 + 0.12^2)/2);
end
