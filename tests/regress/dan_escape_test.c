/* From Dan Evans' C* regression tests (github.com/dde/cstar, test/escape_test.c, MIT licence): escape sequences in character and string constants (Dan Evans' release 2.25 test).
   EXPECT: Standard string with newline String with octal newline String with tab and null */
void test_strings() {
    char *cp;
    cp = "Standard string with newline \n";
    cout << cp << endl;
    cp = "String with octal newline \012";
    cout << cp << endl;
    cp = "String with tab \t and null \0";
    cout << cp << endl;
}

int main() {
    char c;

    c = '\n';
    c = '\t';

    c = '\012';
    c = '\0';

    test_strings();
}
