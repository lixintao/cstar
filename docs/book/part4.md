# Reference A. The grammar of C\*

`[x]` optional, `{x}` any number, `a | b` choice, `"x"` a symbol. In parentheses: the function.

```
program       = { definition } EOF                                        (BLOCK, level 1)
definition    = "#include" ( "<" file ">" | "file" )                      (INCLUDEDIRECTIVE)
              | "#define" name constant [ ";" ]                           (CONSTANTDECLARATION)
              | "typedef" type declarator ";"                             (TYPEDECLARATION)
              | "architecture" topology [ "(" constant ")" ] ";"          (OPTIONS)
              | [ "__global__" ] function
              | declaration
topology      = "shared" | "fullconnect" | "line" | "ring" | "mesh2" | "mesh3"
              | "torus" | "hypercube" | "gpu"

function      = type name "(" [ parameter { "," parameter } ] ")"
                ( ";" | "{" { declaration | statement } "}" )             (FUNCDECLARATION,
                                                                           PROCDECLARATION)
parameter     = [ "value" ] type declarator                               (PARAMETERLIST)
declaration   = [ "__shared__" ] type item { "," item } ";"               (VARIABLEDECLARATION)
item          = declarator [ "=" ( expression | "{" constants "}" | string ) ]
declarator    = { "*" | "stream" } name { "[" [ constant ] "]" }          (C_PNTCHANTYP,
                                                                           C_ARRAYTYP)
type          = [ "const" ] ( "int" | "float" | "double" | "char" | "boolean"
              | "void" | "spinlock" | typename | struct )                 (TYPF)
struct        = "struct" [ tag ] "{" { type declarator ";" } "}"
              | "struct" tag                                              (STRUCTTYP)
constant      = charcon | [ "+" | "-" ] ( number | name )
                [ ( "+" | "-" | "*" ) constant ]                          (CONSTANT)

statement     = "{" { declaration | statement } "}"                       (COMPOUNDSTATEMENT)
              | "if" "(" expression ")" statement [ "else" statement ]    (IFSTATEMENT)
              | "while" "(" expression ")" statement                      (WHILESTATEMENT)
              | "do" statement "while" "(" expression ")" ";"             (DOSTATEMENT)
              | "for" "(" [ list ] ";" [ expression ] ";" [ list ] ")"
                statement                                                 (FORSTATEMENT)
              | "switch" "(" expression ")" "{" { "case" constant ":"
                { statement } | "default" ":" { statement } } "}"         (SWITCHSTATEMENT)
              | "break" ";" | "continue" ";"
              | "return" [ expression ] ";"                               (RETURNSTATEMENT)
              | "forall" name "=" expression "to" expression
                [ "grouping" expression ] [ "@" expression ]
                "do" statement                                            (FORALLSTATEMENT)
              | "fork" [ "[" name { "," name } "]" ]
                [ "(" "@" expression ")" ] statement                      (FORKSTATEMENT)
              | "join" ";"
              | "move" stream [ "to" expression ] ";"                     (MOVESTATEMENT)
              | "cin" { ">>" variable } ";"                               (INPUTSTATEMENT)
              | "cout" { "<<" ( expression | string | "endl" ) } ";"      (OUTPUTSTATEMENT)
              | "cout" "." ( "width" | "precision" ) "(" expression ")" ";"
              | procedure "(" [ list ] ")" ";"                            (CALL, STANDPROC)
              | kernel "<<<" grid "," block ">>>" "(" [ list ] ")" ";"    (CALL)
              | [ expression ] ";"
list          = expression { "," expression }                             (COMMAEXPR)

expression    = or [ ( "=" | "+=" | "-=" | "*=" | "/=" | "%=" ) expression
              | "?" expression ":" expression ]                           (ASSIGNEXPRESSION)
or            = and { "||" and }                                          (OREXPRESSION)
and           = comparison { "&&" comparison }                            (ANDEXPRESSION)
comparison    = sum [ ( "==" | "!=" | "<" | "<=" | ">" | ">=" ) sum ]     (BOOLEXPRESSION)
sum           = term { ( "+" | "-" ) term }                               (SIMPLEEXPRESSION)
term          = factor { ( "*" | "/" | "%" ) factor }                     (TERM)
factor        = number | charcon | string
              | name { selector } [ "??" ] [ "++" | "--" ]
              | function "(" [ list ] ")"
              | "(" expression ")" | "(" type ")" factor
              | ( "!" | "-" | "+" | "*" | "&" | "++" | "--" ) factor
              | "sizeof" "(" type ")" | "new" type
              | "self" | "clock" | "myid" | "seqtime"
              | ( "threadIdx" | "blockIdx" | "blockDim" | "gridDim" )
                "." ( "x" | "y" | "z" )                                   (FACTOR)
selector      = "[" list "]" | "." field | "->" field                     (SELECTOR)
```

This is a readable summary. The parsing functions decide in the details; if this grammar and the code
disagree, that is an exercise.

**Predefined procedures:** `send(s, e)`, `recv(s, v)`, `lock(l)`, `unlock(l)`, `delete p`, `duration(n)`,
`seqon`, `seqoff`.

**Keywords**, in the order of `KEY`:

@@table keywords

# Reference B. Limits

From `cs_defines.h`. Change a limit there and rebuild.

@@table limits

# Reference C. Symbols

The values of `SY` (`enum SYMBOL`, `cs_compile.h`), in order:

@@table symbols

# Reference D. The instruction set

`[T]` is the word on top of the stack, `[T-1]` the one below. X and Y are the operands. The last column
says which source file emits the instruction. Numbers that are not listed are free.

@@table opcodes

# Reference E. Library functions

The number is −ADR of the function in TAB, and its `case` in `EXECLIB` (`library.cpp`, 1–46),
`EXECMPI` (`mpi.cpp`, 50–71) or `EXECCUDA` (`cuda.cpp`, 80–101). Free: 47–49, 72–79, 102 and up.

@@table library

# Reference F. Compile errors

`ERROR(n)`; the last column shows the source files that report it. A message that is only a symbol means that
this symbol was expected.

@@table errors

# Reference G. Run-time halts

An instruction stops the program by setting `il->PS`. The program then prints "HALT AT line IN PROCESS p
BECAUSE OF" and the message.

@@table halts

# Reference H. Options and commands

```
cstar [options] [prog.c]
  -h            help
  -i            start the shell with prog.c opened
  -l            display the listing on the console
  -m            MPI mode
  -Xs -Xb -Xa   print the symbol, block, array tables after compiling
  -Xr           print the float constants and strings
  -Xc           print the code addresses of the functions
  -Xt           trace the instructions during the run
  --gui [--port n] [--no-browser] [prog.c]     the browser workbench
```

@@table commands

# Reference I. Source map

Each file and its functions, with the first sentence of the comment in the source.

@@table functions
