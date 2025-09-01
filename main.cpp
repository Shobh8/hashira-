 

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <cjson/cJSON.h>

 
int char_to_val(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'z') return c - 'a' + 10;
    if (c >= 'A' && c <= 'Z') return c - 'A' + 10;
    return -1;
}

 
long long convert_base_to_decimal(const char* valstr, int base) {
    long long result = 0;
    size_t len = strlen(valstr);
    for (size_t i = 0; i < len; i++) {
        int digit = char_to_val(valstr[i]);
        if (digit < 0 || digit >= base) {
            fprintf(stderr, "Invalid digit %c for base %d\n", valstr[i], base);
            exit(EXIT_FAILURE);
        }
        result = result * base + digit;
    }
    return result;
}

 
int parse_roots_from_json(const char* filename, long long* roots, int max_roots, int* out_n, int* out_k) {
    FILE* fp = fopen(filename, "rb");
    if (!fp) {
        fprintf(stderr, "Cannot open file %s\n", filename);
        return 0;
    }
    fseek(fp, 0, SEEK_END);
    long filesize = ftell(fp);
    rewind(fp);

    char* buffer = malloc(filesize + 1);
    fread(buffer, 1, filesize, fp);
    buffer[filesize] = '\0';
    fclose(fp);

    cJSON* root = cJSON_Parse(buffer);
    free(buffer);
    if (!root) {
        fprintf(stderr, "JSON parsing error\n");
        return 0;
    }

    cJSON* keys = cJSON_GetObjectItem(root, "keys");
    if (!keys) {
        fprintf(stderr, "'keys' not found in JSON\n");
        cJSON_Delete(root);
        return 0;
    }

    *out_n = cJSON_GetObjectItem(keys, "n")->valueint;
    *out_k = cJSON_GetObjectItem(keys, "k")->valueint;

    int count = 0;
    cJSON_ArrayForEach(cJSON* entry, root) {
        if (!cJSON_IsObject(entry) || strcmp(entry->string, "keys") == 0) continue;

        if (count >= max_roots) {
            fprintf(stderr, "Too many roots in input\n");
            cJSON_Delete(root);
            return 0;
        }

        cJSON* base_item = cJSON_GetObjectItem(entry, "base");
        cJSON* val_item = cJSON_GetObjectItem(entry, "value");
        if (!cJSON_IsString(base_item) || !cJSON_IsString(val_item)) {
            fprintf(stderr, "Invalid root format\n");
            cJSON_Delete(root);
            return 0;
        }

        int base = atoi(base_item->valuestring);
        const char* valstr = val_item->valuestring;
        roots[count++] = convert_base_to_decimal(valstr, base);
    }

    cJSON_Delete(root);
    return count;
}

 
void compute_quadratic_coefficients(long long* roots, int n, double* a, double* b, double* c) {
     
    if (n != 2) {
        fprintf(stderr, "Error: Exactly 2 roots are required to solve quadratic coefficients\n");
        exit(EXIT_FAILURE);
    }

    *a = 1.0;
    *b = -(double)(roots[0] + roots[1]);
    *c = (double)(roots[0]) * (double)(roots[1]);
}


void print_c(double c) {
    printf("Computed coefficient c = %.10g\n", c);
}

 
int main(int argc, char* argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s input.json\n", argv[0]);
        return EXIT_FAILURE;
    }

    long long roots[10];
    int n, k;
    int count = parse_roots_from_json(argv[1], roots, 10, &n, &k);
    if (!count) {
        fprintf(stderr, "Failed to parse roots\n");
        return EXIT_FAILURE;
    }

    printf("Parsed %d roots, minimum required k=%d\n", count, k);

    double a, b, c;
    compute_quadratic_coefficients(roots, count, &a, &b, &c);

    print_c(c);
    return 0;
}
