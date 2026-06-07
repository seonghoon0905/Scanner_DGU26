/* 종합 테스트 프로그램 */
void main() {
    char c ='\n';
    double d1 =3.14e+2;
    double d2 = .5;
    double d3 =123.;
    int i;
    @ # $ // 의도적인 오류(Invalid Tokens) 삽입
    for (i =0; i <3; ++i) {
        switch (i) {
            case 0:
                write("Hello\nMiniC!");
                break;
            default:
                goto LABEL;
        }
    }
LABEL:
    do {
        i = i +1;
    } while (i <5);
}