#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>

#include "cofre_ioctl.h"

#define DEV "/dev/cofre"

int main(void)
{
	const char *segredo = "minha-senha-123";
	char out[256];
	int fd, valor, ret;

	fd = open(DEV, O_RDWR);
	if (fd < 0) {
		perror("open " DEV);
		return 1;
	}
	printf("== Cofre de Segredos: bateria de testes ==\n\n");

	/* 1. Escrever o segredo (copy_from_user). */
	ret = write(fd, segredo, strlen(segredo));
	printf("[1] write(\"%s\") -> %d bytes\n", segredo, ret);

	/* 2. Ler de volta (copy_to_user) e comparar. */
	lseek(fd, 0, SEEK_SET);
	memset(out, 0, sizeof(out));
	ret = read(fd, out, sizeof(out) - 1);
	printf("[2] read() -> %d bytes: \"%s\"\n", ret, out);
	if (ret == (int)strlen(segredo) && strcmp(segredo, out) == 0)
		printf("    OK: segredo recuperado corretamente!\n");
	else
		printf("    ERRO: segredo diferente do gravado\n");

	/* 3. Trancar o cofre com a senha 4242. */
	valor = 4242;
	ret = ioctl(fd, COFRE_LOCK, &valor);
	printf("[3] ioctl(COFRE_LOCK, %d) -> %d\n", valor, ret);

	/* 4. Ler trancado deve falhar com EACCES (13). */
	lseek(fd, 0, SEEK_SET);
	ret = read(fd, out, sizeof(out) - 1);
	printf("[4] read() trancado -> %d (errno=%d %s)\n",
	       ret, errno, strerror(errno));
	if (ret < 0 && errno == EACCES)
		printf("    OK: leitura negada como esperado\n");
	else
		printf("    ERRO: leitura deveria ter sido negada\n");

	/* 5. Destrancar com senha errada deve falhar. */
	valor = 1111;
	ret = ioctl(fd, COFRE_UNLOCK, &valor);
	printf("[5] ioctl(COFRE_UNLOCK, %d) senha errada -> %d (errno=%d %s)\n",
	       valor, ret, errno, strerror(errno));
	if (ret < 0 && errno == EACCES)
		printf("    OK: senha errada rejeitada\n");
	else
		printf("    ERRO: senha errada deveria ser rejeitada\n");

	/* 6. Destrancar com a senha correta. */
	valor = 4242;
	ret = ioctl(fd, COFRE_UNLOCK, &valor);
	printf("[6] ioctl(COFRE_UNLOCK, %d) -> %d\n", valor, ret);

	/* 7. Ler de novo, agora deve funcionar e devolver o segredo original. */
	lseek(fd, 0, SEEK_SET);
	memset(out, 0, sizeof(out));
	ret = read(fd, out, sizeof(out) - 1);
	printf("[7] read() destrancado -> %d bytes: \"%s\"\n", ret, out);
	if (ret == (int)strlen(segredo) && strcmp(segredo, out) == 0)
		printf("    OK: segredo intacto apos destrancar\n");
	else
		printf("    ERRO: segredo nao recuperado apos destrancar\n");

	/* 8. Consultar tamanho e estado via ioctl. */
	ioctl(fd, COFRE_GET_SIZE, &valor);
	printf("[8] ioctl(COFRE_GET_SIZE) -> %d bytes\n", valor);
	ioctl(fd, COFRE_GET_STATE, &valor);
	printf("    ioctl(COFRE_GET_STATE) -> %d (0=aberto, 1=trancado)\n", valor);

	/* 9. Apagar o conteudo. */
	ret = ioctl(fd, COFRE_CLEAR);
	printf("[9] ioctl(COFRE_CLEAR) -> %d\n", ret);
	lseek(fd, 0, SEEK_SET);
	memset(out, 0, sizeof(out));
	ret = read(fd, out, sizeof(out) - 1);
	printf("    read() apos clear -> %d bytes (esperado 0)\n", ret);
	if (ret == 0)
		printf("    OK: cofre vazio\n");
	else
		printf("    ERRO: cofre deveria estar vazio\n");

	printf("\n== Fim dos testes ==\n");
	close(fd);
	return 0;
}
