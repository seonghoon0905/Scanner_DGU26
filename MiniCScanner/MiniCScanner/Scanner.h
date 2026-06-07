/***************************************************************
*      scanner routine for Mini C language                    *
*                                   2003. 3. 10               *
***************************************************************/

#pragma once // 헤더파일 중복 선언 방지

#define NO_KEYWORD 16 // Scanner가 인식할 수 있는 키워드의 갯수 (기존 7개에서 9개 확장됨)
#define ID_LENGTH 12 // Identifier(변수명)의 최대 길이

struct tokenType {
	int number; // 토큰 번호, 토큰의 종류를 식별하는 숫자
	union { 
		/* 공용체(union). id와 num이 같은 메모리 공간을 공유함.
		   하나의 토큰은 문자열이나 숫자 둘 중 
		   하나의 값만 가지므로 메모리를 절약하기 위함.*/

		char id[ID_LENGTH]; // 식별자나 키워드인 경우 문자열을 저장
		int num; // 숫자인 경우 실제 값을 저장 
		
		char charValue; // 단일 문자 리터럴을 저장하기 위해 확장됨
		char strValue[80]; // 문자열 리터럴을 저장하기 위해 확장됨
		double dnum; // 실수형 리터럴을 저장하기 위해 확장됨
	} value; // 공용체의 이름을 value로 지정
}; 

enum tsymbol {
	tnull = -1, // 초기 상태
	tnot, tnotequ, tremainder, tremAssign, tident, tnumber,
	/* 0          1            2         3            4          5     */
	tand, tlparen, trparen, tmul, tmulAssign, tplus,
	/* 6          7            8         9           10         11     */
	tinc, taddAssign, tcomma, tminus, tdec, tsubAssign,
	/* 12         13          14        15           16         17     */
	tdiv, tdivAssign, tsemicolon, tless, tlesse, tassign,
	/* 18         19          20        21           22         23     */
	tequal, tgreat, tgreate, tlbracket, trbracket, teof,
	/* 24         25          26        27           28         29     */
	
	// ........... 새로 추가된 리터럴 .................................. //
	tcharacter, tstring, treal,
	/* 30         31          32  */

	//   ...........    word symbols ................................. //
	tbreak, tcase, tchar, tconst, tdefault, tdo,
	/* 33         34          35        36           37         38     */
	tdouble, telse, tfor, tgoto, tif, tint,
	/* 39         40          41        42           43         44     */
	treturn, tswitch, tvoid, twhile,
	/* 45         46          47        48                             */
	tlbrace, tor, trbrace
	/* 49         50          51                             */
};
/* enum tsymbol은 tokentype 구조체의 number에 담길 토큰 번호들의 목록

0: tnot : ! (논리 부정)
1: tnotequ : != (같지 않음)
2: tremainder : % (나머지 연산)
3: tremAssign : %= (나머지 대입)
4: tident : 식별자 (변수명, 함수명 등)
5: tnumber : 숫자 (정수 상수)
6: tand : && (논리 AND)
7: tlparen : ( (왼쪽 소괄호)
8: trparen : ) (오른쪽 소괄호)
9: tmul : * (곱하기)
10: tmulAssign : *= (곱하기 대입)
11: tplus : + (더하기)
12: tinc : ++ (증가)
13: taddAssign : += (더하기 대입)
14: tcomma : , (쉼표)
15: tminus : - (빼기)
16: tdec : -- (감소)
17: tsubAssign : -= (빼기 대입)
18: tdiv : / (나누기)
19: tdivAssign : /= (나누기 대입)
20: tsemicolon : ; (세미콜론)
21: tless : < (작다)
22: tlesse : <= (작거나 같다)
23: tassign : = (대입)
24: tequal : == (같다)
25: tgreat : > (크다)
26: tgreate : >= (크거나 같다)
27: tlbracket : [ (왼쪽 대괄호)
28: trbracket : ] (오른쪽 대괄호)
29: teof : 파일의 끝
30: tconst : const (키워드)
31: telse : else (키워드)
32: tif : if (키워드)
33: tint : int (키워드)
34: treturn : return (키워드)
35: tvoid : void (키워드)
36: twhile : while (키워드)
37: tlbrace : { (왼쪽 중괄호)
38: tor : || (논리 OR)
39: trbrace : } (오른쪽 중괄호)
*/

struct tokenType scanner(); // 스캐너 함수
void printToken(struct tokenType token); // 토큰 출력 함수
