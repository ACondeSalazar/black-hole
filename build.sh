#bear permet de creer les compile commands pour clangd sur vscode (évite les erreurs de com)
rm -f ./compile_commands.json
bear -- make -j