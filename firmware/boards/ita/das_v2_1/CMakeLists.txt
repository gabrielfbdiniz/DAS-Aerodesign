# Compila o codigo de inicializacao critica de hardware da placa DAS V2.1
# Usa nome explicito para funcionar mesmo em diretorios com espacos no caminho (ex.: "DAS V2")
zephyr_library_named(board_das_v2_1)
zephyr_library_sources(board.c)
