#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdarg.h>
#include <string.h>
#include <math.h>
#include <unistd.h>
#include <windows.h>
#include <errno.h>
#include <sys/stat.h>

#define max_part 100
const uint32_t max_32bit = 0xFFFFFFFF;

int is_directory_valid(const char *path);
int is_file_readable(const char *filename);
int xor_encryption(int data, uint32_t key);
void extract_name_ext(char *path, char *filename, char *extention);
void progress_bar(int percent);

int main(int argc, char *argv[]) {
    uint8_t flag_encryption = 0;

    // printf("argc: %d\n\n", argc);

    // for (int8_t i = argc; i >= 0; i--) {
    //     printf("argv[%d]%s. \n", i, argv[i]);
    // }
    // printf("\n\n");

    if ((argc >= 2) && (argc <= 7)) {
        if (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0) {
            printf("Usage: split <input file> <output path> <number of part> [option]\n");
            printf("Usage: join <input path> <output file> [option]\n");
            printf("Options:\n");
            printf("  --encrypt <value>   Encrypt with value (0 - 4294967295)\n");
            printf("  -h, --help          Show this help message\n");

            exit(-1);
        }

        else if (strcmp(argv[1], "split") == 0) {
            char *input_file_path   = NULL;
            char *output_path       = NULL;
            uint8_t numberofpart    = 0;
            uint32_t encryption_key = 0;
            uint64_t file_size      = 0;

            if (argc > 3) {
                printf("argc: %d\n", argc);
                char i = 0;
                while (argv[i]) {
                    printf("argc[%d]: %s\n", i, argv[i]);
                    i++;
                }

                // printf("strcmp(argv[5], --encrypt ): %d\n", strcmp(argv[5], "--encrypt"));
                if (argc <= 5) {
                    printf("useing not encrypted\n");

                    if (! (file_size = is_file_readable(argv[2])))
                        exit(-1);

                    if (! is_directory_valid(argv[3]))
                        exit(-1);

                    printf("numberofpart: %s.\n", argv[4]);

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
                else if (argc <= 7) {
                    if (strcmp(argv[5], "--encrypt") == 0) {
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

                        if (encryption_key > max_32bit) {
                            encryption_key = max_32bit;
                        }

                        input_file_path = argv[2];
                        output_path     = argv[3];
                        flag_encryption = 1;

                        if (((int) (file_size / numberofpart)) < 2) {
                            printf("number of part is to high!\n");
                            exit(-1);
                        }
                    }
                }
                else {
                    printf("Error: Unknown option\n");
                    printf("Use --help for usage information\n");
                    exit(-1);
                }
            }

            else {
                printf(
                    "* Error input -> input format: split <input file> <output path> <number of part> [option]  \n--encrypt < a value 0 - 2^32 "
                    ">\n");

                exit(-1);
            }

            printf("input_file_path: %s\n", input_file_path);
            printf("output_path: %s\n", output_path);
            printf("numberofpart: %s\n", numberofpart);

            FILE *input_file   = NULL;
            FILE *output_files = NULL;

            char **output_file_names = (char **) calloc(numberofpart, sizeof(char *));
            if (output_file_names == NULL) {
                printf("Memory allocation failed!\n");
                return 1;
            }

            char *filename = (char *) calloc(100, sizeof(char));
            if (filename == NULL) {
                printf("Memory allocation failed!\n");
                return 1;
            }
            char *extention = (char *) calloc(100, sizeof(char));
            if (extention == NULL) {
                printf("Memory allocation failed!\n");
                return 1;
            }

            extract_name_ext(input_file_path, filename, extention);

            uint8_t len_filename = strlen(filename) + 5;

            for (uint8_t i = 0; i < numberofpart; i++) {
                output_file_names[i] = (char *) calloc(len_filename, sizeof(char));

                if (output_file_names[i] == NULL) {
                    printf("Memory allocation failed!\n");
                    return 1;
                }
            }

            printf("Memory allocation failed!\n");

            // makeing file names.
            for (uint8_t i = 0; i < numberofpart; i++) {
                snprintf(output_file_names[i], len_filename, "%d_%s", i, filename);
            }

            input_file = fopen(input_file_path, "rb");

            int data = 0, split_pos = 0, file_pos, total_size;

            fseek(input_file, 0, SEEK_END);

            split_pos = (int) (ftell(input_file) / numberofpart);

            total_size = ftell(input_file);

            printf("total size: %d\n", ftell(input_file));
            printf("part size: %d\n", split_pos);
            printf("part num: %d\n", numberofpart);
            printf("\n----------------------------------------------------");

            fseek(input_file, 0, SEEK_SET);

            char *output_filename = (char *) calloc(strlen(output_path) + strlen(output_file_names[0]), sizeof(char));
            if (output_filename == NULL) {
                printf("Memory allocation failed!\n");
                return 1;
            }

            file_pos = split_pos;

            // return 0;
            for (uint8_t i = 0; i < numberofpart; i++) {
                sprintf(output_filename, "%s%s", output_path, output_file_names[i]);

                output_files = fopen(output_filename, "wb");

                if (i < (numberofpart - 1)) {
                    if (flag_encryption) {
                        while (ftell(input_file) < file_pos) {
                            data = fgetc(input_file);
                            data = xor_encryption(data, encryption_key);
                            fputc(data, output_files);
                        }
                    }

                    else {
                        while (ftell(input_file) < file_pos) {
                            data = fgetc(input_file);
                            fputc(data, output_files);
                        }
                    }
                }
                else {
                    printf("last part\n");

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

                // progress_bar((int) ((float) ((float) ftell(input_file) / (float) total_size) * 100.0));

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
        }

        else if (strcmp(argv[1], "join") == 0) {
            printf("in hand of construction...\n");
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
        printf("Error: No input provided\n");
        printf("Usage: split <input file> <output path> <number of part> [--encrypt <value>]\n");
        printf("Use --help for more information\n");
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

int xor_encryption(int data, uint32_t key) { return (int) (data ^ key); }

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
