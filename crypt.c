/*
 * Wii setting.txt decryptor/encryptor
 *
 * Copyright (C) 2026 Techflash
 *
 * Encryption algorithm based on https://wiibrew.org/wiki//title/00000001/00000002/data/setting.txt#Encryption
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define KEY 0x73B5DBFA

static void __attribute__((noreturn)) usage(const char *argv0, int ret) {
	printf(
"Wii setting.txt decryptor/encryptor\r\n\
\r\n\
USAGE:\r\n\
	%s [mode/args]\r\n\
\r\n\
	[mode]: can be one of exactly:\r\n\
		\"decrypt\" - open \"setting_encrypted.txt\" and decrypt\r\n\
			      it into \"setting_clear.txt\".\r\n\
\r\n\
		\"encrypt\" - open \"setting_clear.txt\" and decrypt it\r\n\
			      into \"setting_encrypted.txt\".\r\n\
\r\n\
	[arg]:\r\n\
		\"--help\" - display this help message\r\n", argv0);

	exit(ret);
}

int main(int argc, char *argv[]) {
	unsigned int key = KEY;
	/* decrypt=false to encrypt */
	int ret, i, len, fsize, decrypt;
	unsigned char *buf;
	FILE *fp;

	/* check args */
	if (argc != 2)
		usage(argv[0], 1);

	if (!strcmp(argv[1], "decrypt"))
		decrypt = 1;
	else if (!strcmp(argv[1], "encrypt"))
		decrypt = 0;
	else if (!strcmp(argv[1], "--help") || !strcmp(argv[1], "-h"))
		usage(argv[0], 0);
	else
		usage(argv[0], 1);

	/* get some scratch space */
	buf = malloc(256);
	if (!buf) {
		perror("malloc");
		return 1;
	}
	memset(buf, 0, 256);

	/* pick a file to open */
	if (decrypt)
		fp = fopen("setting_encrypted.txt", "rb");
	else
		fp = fopen("setting_clear.txt", "rb");

	if (!fp) {
		if (decrypt)
			perror("fopen (read setting_encrypted.txt)");
		else
			perror("fopen (read setting_clear.txt)");

		free(buf);
		return 1;
	}

	/* get filesize */
	fseek(fp, 0, SEEK_END);
	fsize = ftell(fp);
	fseek(fp, 0, SEEK_SET);

	if (fsize > 256) {
		printf("file size (%d) too big\r\n", fsize);
		free(buf);
		fclose(fp);
		return 1;
	}

	/* read it in */
	fread(buf, fsize, 1, fp);
	fclose(fp);

	if (decrypt) {
		len = fsize;
		/* account of trailing padding */
		while (len > 1 && !buf[len - 1])
			len--;
	}
	else
		len = strlen(buf);

	/* actually decrypt/encrypt */
	for (i = 0; i < len; i++) {
		buf[i] ^= key & 0xff;
		key = (key << 1) | (key >> 31);
	}

	if (decrypt)
		fp = fopen("setting_clear.txt", "wb");
	else
		fp = fopen("setting_encrypted.txt", "wb");

	if (!fp) {
		perror("fopen (write)");
		free(buf);
		return 1;
	}

	/* write the needed cleartext data back, or the encrypted data + padding */
	if (decrypt)
		ret = fwrite(buf, len, 1, fp);
	else
		ret = fwrite(buf, 256, 1, fp);

	if (ret == 1)
		ret = 0;
	else {
		perror("fwrite");
		ret = 1;
	}

	free(buf);
	fclose(fp);

	if (ret == 0)
		puts("Success");
	else
		puts("Failed");

	return ret;
}
