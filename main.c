#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdarg.h>
#include <string.h>
// #include <math.h>
// #include <unistd.h>
// #include <windows.h>
#include <errno.h>
#include <sys/stat.h>

#define max_part 100
const uint32_t max_32bit = 0xFFFFFFFF;

int is_directory_valid(const char *path);
int is_file_readable(const char *filename);
inline static int xor_encryption(int data, uint32_t key);
void extract_name_ext(char *path, char *filename, char *extention);
void progress_bar(int percent);
void bargraph(uint8_t persent);

int main(int argc, char *argv[]) {
    /// split
    char *input_file_path = NULL;
    char *output_path     = NULL;

    /// join
    char *input_path       = NULL;
    char *output_file_name = NULL;
    char *input_file_name  = NULL;

    uint8_t numberofpart    = 0;
    uint32_t encryption_key = 0;
    uint64_t file_size      = 0;

    uint8_t flag_encryption = 0;

    // printf("argc: %d\n\n", argc);

    // for (int8_t i = argc; i >= 0; i--) {
    //     printf("argv[%d]:%s. \n", i, argv[i]);
    // }
    // printf("\n\n");

    if ((argc >= 2) && (argc <= 8)) {
        if (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0) {
            printf("Usage: split <input file> <output path> <number of part> [option]\n");
            printf("Usage: join <input path> <file name> <output file name>  <number of part> [option]\n");
            printf("Options:\n");
            printf("  --encrypt <value>   Encrypt with value (0 - 4294967295)\n");
            printf("  -h, --help          Show this help message\n");

            exit(-1);
        }

        else if (strcmp(argv[1], "split") == 0) {
            // encrypted
            if ((argv[5] != NULL) && (strcmp(argv[5], "--encrypt") == 0)) {
                printf("useing encryption\n");

                // cheking if the output dir is valid
                if (! is_directory_valid(argv[3]))
                    exit(-1);

                // cheking if the input file is valid
                if (! (file_size = is_file_readable(argv[2])))
                    exit(-1);

                // cheking if part count is valid
                numberofpart = strtol(argv[4], NULL, 10);

                if (numberofpart > max_part) {
                    numberofpart = max_part;
                    printf("out of range of part number, set to 100.\n");
                }
                if (numberofpart <= 2) {
                    printf("out of range of part number | not a valid number.\n");
                    exit(-1);
                }

                // cheking if encryption_key is valid
                encryption_key = strtol(argv[6], NULL, 10);
                printf("encryption_key: %d\n", encryption_key);

                if (encryption_key > max_32bit) {
                    encryption_key = max_32bit;
                }

                if (encryption_key < 1) {
                    printf("* Error: encryption_key is invalid!\n");
                    exit(-1);
                }

                input_file_path = argv[2];
                output_path     = argv[3];
                flag_encryption = 1;

                if (((int) (file_size / numberofpart)) < 2) {
                    printf("number of part is to high!\n");
                    exit(-1);
                }
            }
            // not encrypted
            else if (argv[5] == NULL) {
                printf("useing not encrypted\n");

                if (! (file_size = is_file_readable(argv[2])))
                    exit(-1);

                if (! is_directory_valid(argv[3]))
                    exit(-1);

                numberofpart = strtol(argv[4], NULL, 10);

                if (numberofpart > max_part) {
                    numberofpart = max_part;
                    printf("out of range of part number, set to 100.\n");
                }
                if (numberofpart <= 2) {
                    printf("out of range of part number | not a valid number.\n");
                    exit(-1);
                }

                input_file_path = argv[2];
                output_path     = argv[3];
                flag_encryption = 0;

                if (((int) (file_size / numberofpart)) < 2) {
                    printf("number of part is to high!\n");
                    exit(-1);
                }
            }

            else {
                printf("Error: Unknown option\n");
                printf("Use --help for usage information\n");
                exit(-1);
            }

            FILE *input_file   = NULL;
            FILE *output_files = NULL;

            char **output_file_names = (char **) calloc(numberofpart, sizeof(char *));
            if (output_file_names == NULL) {
                printf("Memory allocation failed!\n");
                exit(-1);
            }

            char *filename = (char *) calloc(100, sizeof(char));
            if (filename == NULL) {
                printf("Memory allocation failed!\n");
                exit(-1);
            }
            char *extention = (char *) calloc(100, sizeof(char));
            if (extention == NULL) {
                printf("Memory allocation failed!\n");
                exit(-1);
            }

            extract_name_ext(input_file_path, filename, extention);

            uint8_t len_filename = strlen(filename) + 5;

            for (uint8_t i = 0; i < numberofpart; i++) {
                output_file_names[i] = (char *) calloc(len_filename, sizeof(char));

                if (output_file_names[i] == NULL) {
                    printf("Memory allocation failed!\n");
                    exit(-1);
                }
            }

            // makeing file names.
            for (uint8_t i = 0; i < numberofpart; i++) {
                snprintf(output_file_names[i], len_filename, "%d_%s", i, filename);
            }

            input_file = fopen(input_file_path, "rb");

            int data = 0, split_pos = 0, file_pos, total_size;

            fseek(input_file, 0, SEEK_END);

            split_pos = (int) (ftell(input_file) / numberofpart);

            total_size = split_pos * numberofpart;

            printf("\ntotal size: %dkb\n", ftell(input_file) >> 10);
            printf("part size: %dkb\n", split_pos >> 10);
            printf("part num: %d\n", numberofpart);
            printf("\n----------------------------------------------------");

            fseek(input_file, 0, SEEK_SET);

            char *output_filename = (char *) calloc(strlen(output_path) + strlen(output_file_names[0]), sizeof(char));
            if (output_filename == NULL) {
                printf("Memory allocation failed!\n");
                exit(-1);
            }

            file_pos = split_pos;
            long tell;

            char *temp = (char *) calloc(strlen(output_path) + 5, sizeof(char));

            strcat(temp, output_path);

            if (*(temp + strlen(temp)) != '/') {
                *(temp + strlen(temp)) = '/';
            }

            /**
             * @bug no need for output_filename can make with output_file_names
             *
             */

            // return 0;
            for (uint8_t i = 0; i < numberofpart; i++) {
                sprintf(output_filename, "%s%s", temp, output_file_names[i]);

                output_files = fopen(output_filename, "wb");
                tell         = ftell(input_file);

                if (i < (numberofpart - 1)) {
                    if (flag_encryption) {
                        while (tell < file_pos) {
                            data = fgetc(input_file);
                            data = xor_encryption(data, encryption_key);
                            fputc(data, output_files);
                            tell++;
                        }
                    }

                    else {
                        while (tell < file_pos) {
                            data = fgetc(input_file);
                            fputc(data, output_files);
                            tell++;
                        }
                    }
                }
                else {
                    if (flag_encryption)
                        while ((data = fgetc(input_file)) != EOF) {
                            data = xor_encryption(data, encryption_key);
                            fputc(data, output_files);
                        }

                    else
                        while ((data = fgetc(input_file)) != EOF) {
                            fputc(data, output_files);
                        }
                }

                // bargraph((int) (((float) file_pos / (float) total_size) * 100.0f));
                progress_bar((int) (((float) file_pos / (float) total_size) * 100.0f));

                file_pos += split_pos;
                fclose(output_files);
            }

            fclose(input_file);

            for (uint8_t i = 0; i < numberofpart; i++) {
                free(output_file_names[i]);
            }
            free(output_file_names);

            free(filename);
            free(extention);
            free(temp);
        }

        // gcc main.c -o ./output/main  ;  ./output/main.exe join  ./input/splited/  image  image.png 10 --encrypt 50
        // gcc main.c -o ./output/main  ;  ./output/main.exe join  ./input/splited/  main  main.jpg  10

        // gcc main.c -o ./output/main  ; ./output/main.exe split  ./input/test.mp4 ./input/splited/ 20
        // gcc main.c -o ./output/main  ;  ./output/main.exe join  ./input/splited/  test  test.mp4  20

        else if (strcmp(argv[1], "join") == 0) {
            // encrypted
            if ((argv[6] != NULL) && (strcmp(argv[6], "--encrypt") == 0)) {
                printf("join useing encryption\n");

                // cheking if the output dir is valid
                if (! is_directory_valid(argv[2]))
                    exit(-1);

                // cheking if part count is valid
                numberofpart = strtol(argv[5], NULL, 10);
                // printf("numberofpart: %d\n", numberofpart);
                // printf("argv[6]: %s\n", argv[6]);

                if (numberofpart > max_part) {
                    numberofpart = max_part;
                    printf("out of range of part number, set to 100.\n");
                }
                if (numberofpart <= 2) {
                    printf("out of range of part number | not a valid number.\n");
                    exit(-1);
                }

                // cheking if encryption_key is valid
                encryption_key = strtol(argv[7], NULL, 10);

                if (encryption_key > max_32bit) {
                    encryption_key = max_32bit;
                }

                if (encryption_key < 1) {
                    printf("* Error: encryption_key is invalid!\n");
                    exit(-1);
                }

                input_path       = argv[2];
                input_file_name  = argv[3];
                output_file_name = argv[4];

                flag_encryption = 1;
            }
            // not encrypted
            else if (argv[6] == NULL) {
                printf("join useing not encrypted\n");

                if (! is_directory_valid(argv[2]))
                    exit(-1);

                numberofpart = strtol(argv[5], NULL, 10);

                if (numberofpart > max_part) {
                    numberofpart = max_part;
                    printf("out of range of part number, set to 100.\n");
                }
                if (numberofpart <= 2) {
                    printf("out of range of part number | not a valid number.\n");
                    exit(-1);
                }

                input_path       = argv[2];
                input_file_name  = argv[3];
                output_file_name = argv[4];

                flag_encryption = 0;
            }

            else {
                printf("Error: Unknown option\n");
                printf("Use --help for usage information\n");
                exit(-1);
            }

            FILE *input_files = NULL;
            FILE *output_file = NULL;

            char **input_file_names = (char **) calloc(numberofpart, sizeof(char *));
            if (input_file_names == NULL) {
                printf("Memory allocation failed!\n");
                exit(-1);
            }

            uint8_t len_filename = strlen(input_file_name) + 50;

            for (uint8_t i = 0; i < numberofpart; i++) {
                input_file_names[i] = (char *) calloc(len_filename, sizeof(char));

                if (input_file_names[i] == NULL) {
                    printf("Memory allocation failed!\n");
                    exit(-1);
                }
            }

            // makeing file names.
            for (uint8_t i = 0; i < numberofpart; i++) {
                snprintf(input_file_names[i], len_filename, "%s%d_%s", input_path, i, input_file_name);

                // cheking if the input file is valid
                if (! (file_size = is_file_readable(input_file_names[i])))
                    exit(-1);
            }

            strcat(input_path, output_file_name);

            output_file = fopen(input_path, "wb");

            ///
            input_files = fopen(input_file_names[0], "rb");

            int data = 0, split_size = 0, total_size = 0;

            fseek(input_files, 0, SEEK_END);

            total_size = (ftell(input_files) * numberofpart);

            split_size = ftell(input_files);

            printf("\ntotal size: %dkb\n", total_size >> 10);
            printf("part size: %dkb\n", split_size >> 10);
            printf("part num: %d\n", numberofpart);
            printf("\n----------------------------------------------------");

            fclose(input_files);

            for (uint8_t i = 0; i < numberofpart; i++) {
                input_files = fopen(input_file_names[i], "rb");
                fseek(input_files, 0, SEEK_SET);

                // printf("name: %s\n", input_file_names[i]);

                if (flag_encryption) {
                    while ((data = fgetc(input_files)) != EOF) {
                        data = xor_encryption(data, encryption_key);
                        fputc(data, output_file);
                    }
                }

                else {
                    while ((data = fgetc(input_files)) != EOF) {
                        fputc(data, output_file);
                    }
                }
                // printf("pos:%d \n", ftell(input_files));
                fclose(input_files);

                // bargraph((int) (((float) i / (float) (numberofpart - 1)) * 100.0f));
                progress_bar((int) (((float) i / (float) (numberofpart - 1)) * 100.0f));
            }

            printf("\nFile joined.\n");

            fclose(input_files);
            fclose(output_file);

            for (uint8_t i = 0; i < numberofpart; i++) {
                free(input_file_names[i]);
            }
            free(input_file_names);
        }

        else {
            printf("* Error wrong command\n");
            printf("Usage: split <input file> <output path> <number of part> [option]\n");
            printf("Usage: join <input path> <output file> [option]\n");
            printf("Options:\n");
            printf("  --encrypt <value>   Encrypt with value (0 - 4294967295)\n");
            printf("  -h, --help          Show this help message\n");

            exit(-1);
        }
    }

    else {
        printf("* Error wrong command\n");
        printf("Usage: split <input file> <output path> <number of part> [option]\n");
        printf("Usage: join <input path> <file name> <output file name>  <number of part> [option]\n");
        printf("Options:\n");
        printf("  --encrypt <value>   Encrypt with value (0 - 4294967295)\n");
        printf("  -h, --help          Show this help message\n");

        exit(-1);
    }

    return 0;
}

int is_file_readable(const char *filename) {
    FILE *file    = fopen(filename, "r");
    uint64_t size = 0;

    if (file == NULL) {
        switch (errno) {
            case ENOENT :
                printf("Error: File '%s' does not exist\n", filename);
                break;
            case EACCES :
                printf("Error: Permission denied - cannot read '%s'\n", filename);
                break;
            default :
                printf("Error: Cannot open file '%s' (error: %d)\n", filename, errno);
        }
        return 0;
    }

    fseek(file, 0, SEEK_END);
    size = ftell(file);
    fclose(file);

    return size;
}

int is_directory_valid(const char *path) {
    struct stat statbuf;

    if (stat(path, &statbuf) != 0) {
        // Path doesn't exist or can't be accessed
        printf("* Error: Path '%s' does not exist or cannot be accessed\n", path);
        return 0;
    }

    if (S_ISDIR(statbuf.st_mode)) {
        return 1; // It's a valid directory
    }
    else {
        printf("* Error: '%s' exists but is not a directory\n", path);
        return 0;
    }
}

inline static int xor_encryption(int data, uint32_t key) { return (int) (data ^ key); }

void extract_name_ext(char *path, char *filename, char *extention) {
    char c = 0, head = 0, index = 0;
    char dot = 0, slash = 0;

    c = *path;

    while (c) {
        c = *(path + index);
        index++;

        if (c == '/')
            slash = index;
    }

    index = slash;
    c     = *path;

    while (c) {
        c = *(path + index);

        if (! dot) {
            *(filename + head) = c;
            head++;
        }
        else {
            *(extention + head) = c;
            head++;
        }

        index++;

        if (*(path + index) == '.') {
            index++;
            dot  = index;
            head = 0;
        }
    }
}

void bargraph(uint8_t persent) {
    char *prog = calloc(50, sizeof(char));

    // uint8_t porgres = 50.0f / persent * 50;
    uint8_t porgres = (uint8_t) ((50.0f * (float) persent) / 100.0f);

    // porgres = persent % 50;

    for (uint8_t i = 0; i < 50; i++) {
        prog[i] = '-';
    }

    for (uint8_t i = 0; i < porgres; i++) {
        prog[i] = '=';
    }

    printf("\r[");
    printf("%s", prog);
    printf("]");

    fflush(stdout);
    printf("  %%%3.d", porgres * 2);

    free(prog);
}

void progress_bar(int percent) {
    printf("\r[");
    int bar_width = 50;
    int pos       = bar_width * percent / 100;

    for (int i = 0; i < bar_width; i++) {
        if (i < pos)
            printf("=");
        else if (i == pos)
            printf(">");
        else
            printf(" ");
    }
    printf("] %3d%%", percent);
    fflush(stdout);
}
