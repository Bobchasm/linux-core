#ifndef LS_H
#define LS_H

void excute_ls(int argc, char *args[10]);
void sim_ls(int is_a_opt, int is_A_opt, int is_l_opt, int is_h_opt, int is_F_opt, int is_G_opt);
const char* opt_h(off_t size);
char get_file_type_char(mode_t mode);
char* get_classify_suffix(mode_t mode);
void printSimHelp();

#endif