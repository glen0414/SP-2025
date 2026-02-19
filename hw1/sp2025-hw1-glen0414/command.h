
size_t paragraphs(void);//the number of paragraphs
off_t paragraph_offset(size_t idx);//the exact offset corresponding to idx

int read_paragraph(size_t idx , char** out);

int update_same_size(size_t idx , const char *in , size_t len);
int update_resize(size_t idx , const char *in , size_t new_len);

int process_command(char *s , int fd);
