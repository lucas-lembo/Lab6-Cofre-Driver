# MC504 – Pseudo device driver "Cofre de Segredos" (`/dev/cofre`)

Este repositório contém a implementação de um pseudo device driver de caractere para o kernel Linux, carregável como módulo, além do programa de teste utilizado para validação.

## Funcionalidade
Foi implementado um "cofre de segredos" no kernel Linux, exposto como o dispositivo `/dev/cofre`. O driver mantém um buffer global protegido por mutex: uma escrita (`write`) armazena uma informação no buffer via `copy_from_user()`, e uma leitura (`read`) a recupera para o espaço de usuário via `copy_to_user()`.

Como mecanismo de configuração, o driver oferece comandos `ioctl` que permitem trancar e destrancar o cofre com uma senha numérica, apagar o conteúdo e consultar o tamanho e o estado. Com o cofre trancado, as operações de leitura e escrita são recusadas com `EACCES` até que a senha correta seja informada.

| Comando `ioctl`   | Descrição |
| ----------------- | --------- |
| `COFRE_LOCK`      | Define uma senha numérica e tranca o cofre. |
| `COFRE_UNLOCK`    | Destranca o cofre, se a senha informada bater. |
| `COFRE_CLEAR`     | Apaga o conteúdo do cofre. |
| `COFRE_GET_SIZE`  | Retorna quantos bytes estão armazenados. |
| `COFRE_GET_STATE` | Retorna o estado: 0 = aberto, 1 = trancado. |
  
## Arquivos
  
| Arquivo         | Descrição |
| --------------- | --------- |
| `cofre.c`       | Código do driver (módulo do kernel). |
| `cofre_ioctl.h` | Definições dos comandos `ioctl`, compartilhadas com o espaço de usuário. |
| `test_cofre.c`  | Programa de teste que exercita `write`, `read` e todos os `ioctl`. |
| `Makefile`      | Compila o módulo e o programa de teste. |

## Compilação

Compile o módulo (`cofre.ko`) e o programa de teste (`test_cofre`):

```bash
make

Execução

Copie cofre.ko e test_cofre para dentro da máquina virtual e, já como root,
execute:

# carrega o módulo (cria /dev/cofre)
insmod cofre.ko
dmesg | tail -n 5
ls -l /dev/cofre

# armazenamento e recuperação via shell
echo "segredo-via-shell" > /dev/cofre     # write -> copy_from_user
cat /dev/cofre                            # read  -> copy_to_user

# bateria completa de testes (write / read / ioctl)
./test_cofre
# descarrega o módulo
rmmod cofre
dmesg | tail -n 3

