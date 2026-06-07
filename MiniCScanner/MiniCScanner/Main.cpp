#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>

#include "Scanner.h"

void icg_error(int n); // 컴파일러 에러 출력 함수

FILE *astFile;         // AST file
FILE *sourceFile;      // miniC source program
FILE *ucodeFile;       // ucode file

#define FILE_LEN 256

int main(int argc, char *argv[])
{
	// argv[0]에는 "\ScannerTest.exe" , argv[1]에는 파일의 경로가 담김
	
	char fileName[FILE_LEN];
	int err;

	printf(" *** start of Mini C Compiler\n");
	if (argc != 2) { // 전달 받은 인자의 개수가 2개가 아니면 에러 출력
		icg_error(1); // 에러 코드 1번 호출
		exit(1); // 프로그램 종료
	}
	
	strcpy_s(fileName, argv[1]); // 전달 받은 파일 이름을 fileName에 저장
	printf("   * source file name: %s\n", fileName); // 파일 이름 출력

	err = fopen_s(&sourceFile, fileName, "r");
	if (err != 0) { // 파일 열기 실패 시 에러 출력
		icg_error(2); // 에러 코드 2번 호출
		exit(1); // 프로그램 종료
	}
	
	
	struct tokenType token;
	
	printf(" === start of Scanner\n");
	
	token = scanner(); // 첫 번째 토큰 저장 
	
	while (token.number != teof) { // 토큰 번호가 파일의 끝을 가리킬 때까지 시행

		printf("Current Token --> ");
		printToken(token); // 토큰 번호, 토큰 이름, 토큰 값 출력 
		                   // (토큰 값은 없는 경우 생략)
		token = scanner(); // 다음 토큰 읽기
		
	} /* while (1) */


	printf(" === start of Parser\n");
	printf(" > Not yet implemented...\n");
	//root = parser();
	//printTree(root, 0);
	
	printf(" === start of ICG\n");
	printf(" > Not yet implemented...\n");

	//codeGen(root);

	// Scanner 구현이 주 목적이므로 Parser, ICG는 생략 

	printf(" *** end   of Mini C Compiler\n");
	return 0;
} // end of main

void icg_error(int n)
{
	printf("icg_error: %d\n", n);
	//3:printf("A Mini C Source file must be specified.!!!\n");
	//"error in DCL_SPEC"
	//"error in DCL_ITEM"
}
