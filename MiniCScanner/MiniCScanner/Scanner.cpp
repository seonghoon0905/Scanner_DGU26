/***************************************************************
*      scanner routine for Mini C language                    *
***************************************************************/

#include <stdio.h>
#include <string.h>
#include <ctype.h>

#include "Scanner.h" 

extern FILE *sourceFile; /* miniC source program:
						 Main.cpp에서 받은 파일을 불러옴*/

int superLetter(char ch); // ch를 검사하여 알파벳 혹은 '_'인지 확인 
int superLetterOrDigit(char ch); // ch를 검사하여 알파벳, '_', 숫자인지 확인 
int getNumber(char firstCharacter); // firstcharacter를 읽고 8, 10, 16진수 숫자를 반환
int hexValue(char ch); // ch를 읽고 16진수 값을 반환
void lexicalError(int n); // 문법에 어긋나는 글자가 들어오면 에러 메시지를 출력
// 상단 5개의 함수는 scanner 함수를 보조함

const char *tokenName[] = {
	"!",        "!=",      "%",       "%=",     "%ident",   "%number",
	/* 0          1           2         3          4          5        */
	"&&",       "(",       ")",       "*",      "*=",       "+",
	/* 6          7           8         9         10         11        */
	"++",       "+=",      ",",       "-",      "--",	    "-=",
	/* 12         13         14        15         16         17        */
	"/",        "/=",      ";",       "<",      "<=",       "=",
	/* 18         19         20        21         22         23        */
	"==",       ">",       ">=",      "[",      "]",        "eof",
	/* 24         25         26        27         28         29        */
	
	"%character", "%string", "%real",
	/* 30         31         32        */

	//   ...........    word symbols ................................. //
	"break",    "case",     "char",    "const",   "default", "do",
	/* 33         34         35        36         37         38        */
	"double",   "else",     "for",     "goto",    "if",      "int",
	/* 39         40         41        42         43         44        */
	"return",   "switch",   "void",    "while",
	/* 45         46         47        48                              */
	"{",        "||",       "}"
	/* 49         50         51                              */
}; 
/* Scanner.h의 enum tsymbol의 번호 순서와 동일
추후 printToken 함수에서 토큰 번호가 무엇을 의미하는지 명시하기 위해 사용 */

const char *keyword[NO_KEYWORD] = {
	"break", "case", "char", "const", "default", "do", "double", "else", "for", "goto", "if", "int", "return", "switch", "void", "while"
}; // 키워드 목록, 차후 identifier와 구분하기 위해 사용 (9개 추가되어 재정렬됨)

enum tsymbol tnum[NO_KEYWORD] = {
	tbreak, tcase, tchar, tconst, tdefault, tdo, tdouble, telse, tfor, tgoto, tif, tint, treturn, tswitch, tvoid, twhile
}; // keyword 배열의 인덱스와 동일, 각 키워드의 token 번호를 저장 (9개 추가되어 재정렬됨)

struct tokenType scanner()
{
	struct tokenType token;
	int i, index;
	char ch, id[ID_LENGTH];

	token.number = tnull;

	do {
		while (isspace(ch = fgetc(sourceFile)));	/* state 1: skip blanks
			sourceFile에서 글자를 하나씩 가져오고, 공백이라면 다음 글자를 가져옴.
			가져온 글자를 char 형 변수 ch에 저장.*/

		if (superLetter(ch)) { // identifier or keyword
			// 읽은 글자가 알파벳 혹은 '_'인 경우는 이는 변수명 혹은 키워드임

			i = 0;
			do {
				if (i < ID_LENGTH) id[i++] = ch; // ID_LENGTH 미만일 때 id 배열에 글자 저장
				ch = fgetc(sourceFile); // 변수명 혹은 키워드에 이어지는 글자를 읽어옴
			} while (superLetterOrDigit(ch)); // 글자가 알파벳, 숫자, '_'인 경우 반복

			if (i >= ID_LENGTH) lexicalError(1); // 변수명 길이가 지정 상수 값을 초과하면 에러 
			
			id[i] = '\0'; // id 문자열의 끝을 나타냄

			ungetc(ch, sourceFile); //  retract : 읽어온 문자들 중 마지막 문자를 다시 집어넣음
			
			/* find the identifier in the keyword table : 
			   keyword 목록을 차례대로 비교하여 id와 일치하는 키워드가 있는지 확인 */
			for (index = 0; index < NO_KEYWORD; index++)
				if (!strcmp(id, keyword[index])) break; 
				/* strcmp : 두 문자열을 비교하여 같으면 0 반환
				   0인 경우 반복문 탈출 */

			if (index < NO_KEYWORD)    /* found, keyword exit : 
									   키워드이므로 token.number에 키워드 번호 저장 */
				token.number = tnum[index]; 
			else {                     /* not found, identifier exit : 
									   키워드가 아니므로 token.number에 식별자 번호 저장 */
				token.number = tident;
				strcpy_s(token.value.id, id);
			}
		}  /* end of identifier or keyword :
			  변수명 혹은 키워드 식별 끝 */

		else if (isdigit(ch)) {  /* number:
								 처음 읽은 글자가 숫자일시 해당 구역으로 진입*/

			int integerPart = getNumber(ch); // 진수 변환 및 숫자 변환은 getNumber 함수에게 인계
			ch = fgetc(sourceFile);
			if (ch == '.') { // 소수점이 이어지는 경우 실수형(Double) 리터럴로 파싱 (A -> B)
				double fraction = 0.0;
				double divisor = 10.0;
				ch = fgetc(sourceFile);
				while (isdigit(ch)) { // 소수부 파싱 (B -> C). 숫자가 없으면 123. 숏폼으로 정상 인식
					fraction += (ch - '0') / divisor;
					divisor *= 10.0;
					ch = fgetc(sourceFile);
				}
				double dnum = (double)integerPart + fraction;
				
				// 지수부 파싱 (C -> D)
				if (ch == 'e' || ch == 'E') {
					ch = fgetc(sourceFile);
					int expSign = 1;
					if (ch == '+') ch = fgetc(sourceFile); // D -> F
					else if (ch == '-') { expSign = -1; ch = fgetc(sourceFile); } // D -> G
					
					if (isdigit(ch)) { // F/G/D -> E
						int exponent = 0;
						while (isdigit(ch)) {
							exponent = exponent * 10 + (ch - '0');
							ch = fgetc(sourceFile);
						}
						double multiplier = 1.0;
						for (int k = 0; k < exponent; ++k) multiplier *= 10.0;
						if (expSign == 1) dnum *= multiplier;
						else dnum /= multiplier;
					} else {
						lexicalError(4); // 지수 뒤에 숫자가 없음
					}
				}
				ungetc(ch, sourceFile); // retract
				token.number = treal; 
				token.value.dnum = dnum;
			} else {
				token.number = tnumber; // 정수형 토큰 번호 부여
				token.value.num = integerPart;
				ungetc(ch, sourceFile); // retract
			}
		}
		else switch (ch) {  /* special character:
							특수 심벌을 처리하는 구역 */
		case '\'': /* character literal: 단일 문자 파싱 */
			ch = fgetc(sourceFile);
			if (ch == '\\') { // 이스케이프 문자 지원
				ch = fgetc(sourceFile);
				if (ch == 'n') ch = '\n';
				else if (ch == 't') ch = '\t';
				else if (ch == '\\') ch = '\\';
				else if (ch == '\'') ch = '\'';
			}
			token.number = tcharacter;
			token.value.charValue = ch;
			ch = fgetc(sourceFile); // 닫는 따옴표 읽기
			if (ch != '\'') {
				lexicalError(4); // 유효하지 않은 문자열 형식 에러
				ungetc(ch, sourceFile);
			}
			break;
		case '"': /* string literal: 문자열 파싱 (오토마타 상태 전이 적용) */
			i = 0;
			ch = fgetc(sourceFile);
			while (ch != '"' && ch != EOF) { // 상태 A
				if (ch == '\\') { // 상태 C (Escape)
					ch = fgetc(sourceFile);
					if (ch == 'n') ch = '\n';
					else if (ch == 't') ch = '\t';
					else if (ch == '"') ch = '"';
					else if (ch == '\\') ch = '\\';
				}
				if (i < 79) token.value.strValue[i++] = ch; // 80바이트 초과 방지
				ch = fgetc(sourceFile);
			}
			token.value.strValue[i] = '\0';
			token.number = tstring; // 상태 B (Accept)
			if (ch == EOF) lexicalError(4); // 문자열이 닫히지 않은 경우 에러
			break;
		case '.': /* double literal starting with dot: .45 숏폼 파싱 */
			{
				double fraction = 0.0;
				double divisor = 10.0;
				ch = fgetc(sourceFile);
				if (isdigit(ch)) {
					while (isdigit(ch)) {
						fraction += (ch - '0') / divisor;
						divisor *= 10.0;
						ch = fgetc(sourceFile);
					}
					double dnum = fraction;
					
					if (ch == 'e' || ch == 'E') { // 지수부 파싱
						ch = fgetc(sourceFile);
						int expSign = 1;
						if (ch == '+') ch = fgetc(sourceFile);
						else if (ch == '-') { expSign = -1; ch = fgetc(sourceFile); }
						
						if (isdigit(ch)) {
							int exponent = 0;
							while (isdigit(ch)) {
								exponent = exponent * 10 + (ch - '0');
								ch = fgetc(sourceFile);
							}
							double multiplier = 1.0;
							for (int k = 0; k < exponent; ++k) multiplier *= 10.0;
							if (expSign == 1) dnum *= multiplier;
							else dnum /= multiplier;
						} else {
							lexicalError(4);
						}
					}
					ungetc(ch, sourceFile);
					token.number = treal;
					token.value.dnum = dnum;
				} else {
					ungetc(ch, sourceFile);
					printf("Current character : .");
					lexicalError(4);
				}
			}
			break;
		case '/':
			ch = fgetc(sourceFile);
			if (ch == '*')			/* text comment:
									여러줄 주석 처리 */
				do {
					while (ch != '*') ch = fgetc(sourceFile); // '*'가 나올 때까지 글자들을 읽음
					ch = fgetc(sourceFile); 
				} while (ch != '/'); // 만일 '*' 이후의 글자가 '/'라면 주석 종료

			else if (ch == '/')		/* line comment:
									한 줄 주석 처리 */
				while (fgetc(sourceFile) != '\n'); // 개행이 나올 때까지 글자들을 읽음

			else if (ch == '=')  token.number = tdivAssign; // /= 토큰 번호 부여
			else {
				token.number = tdiv; // 나눗셈 기호 토큰 번호 부여
				ungetc(ch, sourceFile); /* retract:
										나눗셈 기호 다음에 무관한 글자를 다시 집어넣음 */
			}
			break;
		case '!':
			ch = fgetc(sourceFile);
			if (ch == '=')  token.number = tnotequ; // != 토큰 번호 부여
			else {
				token.number = tnot; // ! 토큰 번호 부여
				ungetc(ch, sourceFile); // retract
			}
			break;
		case '%':
			ch = fgetc(sourceFile);
			if (ch == '=') {
				token.number = tremAssign; // %= 토큰 번호 부여
			}
			else {
				token.number = tremainder; // % 토큰 번호 부여
				ungetc(ch, sourceFile); // retract
			}
			break;
		case '&':
			ch = fgetc(sourceFile);
			if (ch == '&')  token.number = tand; // && 토큰 번호 부여
			else {
				lexicalError(2); // & 단일 기호는 MiniC 문법에 없으므로 에러 출력
				ungetc(ch, sourceFile);  // retract
			}
			break;
		case '*':
			ch = fgetc(sourceFile);
			if (ch == '=')  token.number = tmulAssign; // *= 토큰 번호 부여
			else {
				token.number = tmul; // * 토큰 번호 부여
				ungetc(ch, sourceFile);  // retract
			}
			break;
		case '+':
			ch = fgetc(sourceFile);
			if (ch == '+')  token.number = tinc; // ++ 토큰 번호 부여
			else if (ch == '=') token.number = taddAssign; // += 토큰 번호 부여
			else {
				token.number = tplus; // + 토큰 번호 부여
				ungetc(ch, sourceFile);  // retract
			}
			break;
		case '-':
			ch = fgetc(sourceFile);
			if (ch == '-')  token.number = tdec; // -- 토큰 번호 부여
			else if (ch == '=') token.number = tsubAssign; // -= 토큰 번호 부여
			else {
				token.number = tminus; // - 토큰 번호 부여
				ungetc(ch, sourceFile);  // retract
			}
			break;
		case '<':
			ch = fgetc(sourceFile);
			if (ch == '=') token.number = tlesse; // <= 토큰 번호 부여
			else {
				token.number = tless; // < 토큰 번호 부여
				ungetc(ch, sourceFile);  // retract
			}
			break;
		case '=':
			ch = fgetc(sourceFile);
			if (ch == '=')  token.number = tequal; // == 토큰 번호 부여
			else {
				token.number = tassign; // = 토큰 번호 부여
				ungetc(ch, sourceFile);  // retract
			}
			break;
		case '>':
			ch = fgetc(sourceFile);
			if (ch == '=') token.number = tgreate; // >= 토큰 번호 부여
			else {
				token.number = tgreat; // > 토큰 번호 부여
				ungetc(ch, sourceFile);  // retract
			}
			break;
		case '|':
			ch = fgetc(sourceFile);
			if (ch == '|')  token.number = tor; // || 토큰 번호 부여
			else {
				lexicalError(3); // | 단일 기호는 MiniC 문법에 없으므로 에러 출력
				ungetc(ch, sourceFile);  // retract
			}
			break;
		case '(': token.number = tlparen;         break; // ( 토큰 번호 부여
		case ')': token.number = trparen;         break; // ) 토큰 번호 부여
		case ',': token.number = tcomma;          break; // , 토큰 번호 부여
		case ';': token.number = tsemicolon;      break; // ; 토큰 번호 부여
		case '[': token.number = tlbracket;       break; // [ 토큰 번호 부여
		case ']': token.number = trbracket;       break; // ] 토큰 번호 부여
		case '{': token.number = tlbrace;         break; // { 토큰 번호 부여
		case '}': token.number = trbrace;         break; // } 토큰 번호 부여
		case EOF: token.number = teof;            break; // 파일의 끝(EOF) 토큰 번호 부여
		default: {
			printf("Current character : %c", ch);
			lexicalError(4); // 등록되지 않은 알 수 없는 기호가 들어오면 에러 출력
			break;
		}

		} // switch end
	} while (token.number == tnull);
	return token;
} // end of scanner

void lexicalError(int n)
{
	printf(" *** Lexical Error : ");
	// 구문 분석 에러
	switch (n) {
	case 1: printf("an identifier length must be less than %d.\n", ID_LENGTH);
	// CS1 : 변수명의 길이는 ID_LENGTH 이하여야 합니다.
		break;
	case 2: printf("next character must be &\n");
	// CS2 : 다음 글자는 '&'이여야 함
		break;
	case 3: printf("next character must be |\n");
	// CS3 : 다음 글자는 '|'이여야 함
		break;
	case 4: printf("invalid character\n");
	// CS4 : 유효하지 않은 글자 
		break;
	}
}

int superLetter(char ch)
{
	if (isalpha(ch) || ch == '_') return 1; 
	// ch가 알파벳 혹은 '_'인 경우 1 반환 
	else return 0;
}

int superLetterOrDigit(char ch)
{
	if (isalnum(ch) || ch == '_') return 1;
	// ch가 알파벳 혹은 '_' 혹은 숫자인 경우 1 반환 
	else return 0;
}

int getNumber(char firstCharacter) // 실 숫자 값 반환 
{
	int num = 0;
	int value;
	char ch;

	if (firstCharacter == '0') { // 시작 글자가 0인 경우 
		ch = fgetc(sourceFile);
		if ((ch == 'X') || (ch == 'x')) {		/* hexa decimal :
												다음 글자가 x, X인 경우 16진수*/
			while ((value = hexValue(ch = fgetc(sourceFile))) != -1)
				// hexValue 함수를 호출하여 16진수 변환 
				num = 16 * num + value;
		}
		else if ((ch >= '0') && (ch <= '7'))	/* octal :
												다음 글자가 0~7인 경우 8진수*/
			do {
				num = 8 * num + (int)(ch - '0'); // 8진수 변환
				ch = fgetc(sourceFile);          // 다음 글자 읽기
			} while ((ch >= '0') && (ch <= '7'));// 숫자인 경우 반복
		else num = 0; /* zero :
					 다음 글자가 x, X, 0~7 모두 아닌 경우 0으로 판단*/
	}
	else { /* decimal :
		   firstCharacter가 0이 아닌 경우 10진수*/
		ch = firstCharacter; // firstCharacter를 ch에 저장
		do {
			num = 10 * num + (int)(ch - '0'); // 10진수 변환
			ch = fgetc(sourceFile); // 다음 글자 읽기
		} while (isdigit(ch)); // 숫자인 경우 반복
	}
	ungetc(ch, sourceFile);  /*  retract :
							 마지막 읽은 문자를 다시 집어넣음*/
	return num;
}

int hexValue(char ch) // ch의 16진수 값을 반환
{
	switch (ch) {
	case '0': case '1': case '2': case '3': case '4':
	case '5': case '6': case '7': case '8': case '9':
		return (ch - '0'); 
	case 'A': case 'B': case 'C': case 'D': case 'E': case 'F':
		return (ch - 'A' + 10);
	case 'a': case 'b': case 'c': case 'd': case 'e': case 'f':
		return (ch - 'a' + 10);
	default: return -1;
	}
}

void printToken(struct tokenType token) // 토큰 정보를 화면에 출력하는 함수
{
	if (token.number == tident) // 식별자인 경우 변수명(id) 출력
		printf("number: %d, value: %s\n", token.number, token.value.id);
	else if (token.number == tnumber) // 숫자인 경우 실제 값(num) 출력
		printf("number: %d, value: %d\n", token.number, token.value.num);
	else if (token.number == tcharacter) // 단일 문자 리터럴 출력
		printf("number: %d, value: '%c'\n", token.number, token.value.charValue);
	else if (token.number == tstring) // 문자열 리터럴 출력
		printf("number: %d, value: \"%s\"\n", token.number, token.value.strValue);
	else if (token.number == treal) // 실수형 리터럴 출력
		printf("number: %d, value: %lf\n", token.number, token.value.dnum);
	else // 그 외 기호나 키워드인 경우 tokenName 배열에서 이름표를 찾아 출력
		printf("number: %d(%s)\n", token.number, tokenName[token.number]);

}