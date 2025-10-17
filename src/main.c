#include <zephyr.h>
#include <sys/printk.h>
#include <sys/util.h>
#include <random/rand32.h>
#include <string.h>

#define STACK_SIZE 1024
#define MSG_SIZE sizeof(struct sensor_data)
#define MSGQ_MAX_MSGS 10

/* Estrutura dos dados do sensor */
struct sensor_data {
    char tipo[16];
    float valor;
};

/* Filas de mensagens */
K_MSGQ_DEFINE(msgq_entrada, MSG_SIZE, MSGQ_MAX_MSGS, 4);
K_MSGQ_DEFINE(msgq_saida, MSG_SIZE, MSGQ_MAX_MSGS, 4);

/* ===================== PRODUTORES ===================== */
void produtor_temp(void) {
    struct sensor_data d;
    while (1) {
        d.valor = 15.0f + ((float)sys_rand32_get() / UINT32_MAX) * 20.0f; // 15 a 35
        strcpy(d.tipo, "temp");
        if (k_msgq_put(&msgq_entrada, &d, K_NO_WAIT) != 0) {
            printk("[Temp] Fila cheia, descartando valor.\n");
        }
        k_sleep(K_MSEC(1000));
    }
}

void produtor_umid(void) {
    struct sensor_data d;
    while (1) {
        d.valor = 30.0f + ((float)sys_rand32_get() / UINT32_MAX) * 50.0f; // 30 a 80
        strcpy(d.tipo, "umid");
        if (k_msgq_put(&msgq_entrada, &d, K_NO_WAIT) != 0) {
            printk("[Umid] Fila cheia, descartando valor.\n");
        }
        k_sleep(K_MSEC(1200));
    }
}

/* ===================== FILTRO ===================== */
void filtro(void) {
    struct sensor_data entrada, saida;

    while (1) {
        if (k_msgq_get(&msgq_entrada, &entrada, K_FOREVER) == 0) {
            bool valido = false;

            if (strcmp(entrada.tipo, "temp") == 0 &&
                entrada.valor >= 18.0f && entrada.valor <= 30.0f) {
                valido = true;
            } else if (strcmp(entrada.tipo, "umid") == 0 &&
                       entrada.valor >= 40.0f && entrada.valor <= 70.0f) {
                valido = true;
            }

            if (valido) {
                k_msgq_put(&msgq_saida, &entrada, K_NO_WAIT);
            } else {
                printk("[LOG] Dado inválido: %s = %.2f\n", entrada.tipo, entrada.valor);
            }
        }
    }
}

/* ===================== CONSUMIDOR ===================== */
void consumidor(void) {
    struct sensor_data s;
    while (1) {
        if (k_msgq_get(&msgq_saida, &s, K_FOREVER) == 0) {
            printk("[OK] %s = %.2f\n", s.tipo, s.valor);
        }
    }
}

/* ===================== THREADS ===================== */
K_THREAD_DEFINE(prod_temp_id, STACK_SIZE, produtor_temp, NULL, NULL, NULL, 3, 0, 0);
K_THREAD_DEFINE(prod_umid_id, STACK_SIZE, produtor_umid, NULL, NULL, NULL, 3, 0, 0);
K_THREAD_DEFINE(filtro_id, STACK_SIZE, filtro, NULL, NULL, NULL, 2, 0, 0);
K_THREAD_DEFINE(consumidor_id, STACK_SIZE, consumidor, NULL, NULL, NULL, 1, 0, 0);

void main(void) {
    printk("=== Estufa Inteligente - Threads e Filas ===\n");
}
