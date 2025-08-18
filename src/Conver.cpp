/*************************************************************************
    > File Name: Convert.cpp
    > Author: ARTC
    > Descripttion:
    > Created Time: 2022-08-17
 ************************************************************************/

#include <stdio.h>
#include <string.h>
#include <iconv.h>
#include <stdlib.h>
#include <errno.h>

#include "Log_Message.h"
#include "Convert.h"


static bool Charset_Convert(const char *From_Charset, const char *To_Charset,
			char *Iput, size_t Inlen, char *Oput, size_t Outlen)
{
	iconv_t icd = (iconv_t)-1;
	size_t sRet = -1;
	char *pIn = Iput;
	char *pOut = Oput;
	size_t outLen = Outlen;

	icd = iconv_open(To_Charset, From_Charset);
	if ((iconv_t)-1 == icd){
		log_message(ERROR, "Charset_Convert -> iconv_open : %s", strerror(errno));
		return -1;
	}

	sRet = iconv(icd, &pIn, &Inlen, &pOut, &Outlen);
	if ((size_t)-1 == sRet){
		log_message(ERROR, "Charset_Convert -> iconv : %s", strerror(errno));
		iconv_close(icd);
		return -1;
	}

	Oput[outLen - Outlen] = 0;
	iconv_close(icd);
	return (int)(outLen - Outlen);
}

bool GBK_TO_UTF8(char *Iput, char *Oput){
	size_t ILen = strlen(Iput);
	size_t OLen = ILen * 3;

	if(Iput == NULL || Oput == NULL || ILen <= 0){
		return false;
	}
	return Charset_Convert("GBK", "UTF-8", Iput, ILen, Oput, OLen);
}

