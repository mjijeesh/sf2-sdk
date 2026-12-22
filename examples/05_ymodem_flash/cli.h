#ifndef M2S_SPI_CLI_H
#define M2S_SPI_CLI_H

void cli_init(void);
void cli_poll(void);
void cli_exec(const char *line);

#endif /* M2S_SPI_CLI_H */
