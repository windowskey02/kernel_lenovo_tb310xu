cmd_scripts/genksyms/genksyms := clang  -fuse-ld=lld -o scripts/genksyms/genksyms scripts/genksyms/genksyms.o scripts/genksyms/parse.tab.o scripts/genksyms/lex.lex.o   
