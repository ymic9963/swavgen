/*
    swavgen : Simple Wav(e) Generator
    Copyright (C) 2027 Yiannis Michael (ymic9963)

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <https://www.gnu.org/licenses/>.
*/

#include "swavgen.h"

swavgen_config_t init_config(void)
{
    swavgen_config_t config = {0};

    config.f = 440.0f;
    config.type = SINE;
    config.a = 1.0f;
    config.f_s = 48000;
    config.duration = 1.0f;
    config.T = 1.0f / 440.0f; // 1 / f
    config.channels = 1;
    config.filename = "swavgen.wav";
    config.encoding = WAVE_FORMAT_IEEE_FLOAT;
    config.bytes_per_sample = 4; // default to 32-bit samples
    config.valid_bits = 4 * 8; // bytes_per_sample * 8
    config.representation = SIGNED;
    config.seed = UINT32_MAX; // initialise the random seed
    config.comment_code = COMMENT_NONE;

    return config;
}

list_info_chunk_t init_list_info(void)
{
    list_info_chunk_t list_info_chunk = {0};

    memcpy(list_info_chunk.chunkID, "LIST", 4);
    memcpy(list_info_chunk.list_type, "INFO", 4);
    memcpy(list_info_chunk.tags.tagID, "ISFT", 4);
    memcpy(list_info_chunk.tags.text, VERSION_STR_SHORT, strlen(VERSION_STR_SHORT));
    list_info_chunk.tags.tag_size = sizeof(list_info_chunk.tags.text);
    list_info_chunk.chunk_size = sizeof(list_info_chunk.list_type) + sizeof(list_info_chunk.tags);

    return list_info_chunk;
}
DEFINE_PARSER(uint8_t, strtol(optarg, &endptr, 10), UINT8_MAX, 0)       // parse_uint8_t()
DEFINE_PARSER(uint32_t, strtoul(optarg, &endptr, 10), UINT32_MAX, 0)    // parse_uint32_t()
DEFINE_PARSER(uint64_t, strtoul(optarg, &endptr, 10), UINT64_MAX, 0)    // parse_uint64_t()
DEFINE_PARSER(double, strtod(optarg, &endptr), FLT_MAX, FLT_MIN)        // parse_double()

DEFINE_SETTER(wave_type, WAVE_TYPES_SIZE, "wave type")                       // set_wave_type()
DEFINE_SETTER(encoding, ENCODINGS_SIZE, "encoding")                          // set_encoding()
DEFINE_SETTER(representation, REPRESENTATIONS_SIZE, "binary representation") // set_representation()
DEFINE_SETTER(note, NOTES_SIZE, "note")                                      // set_note()

int set_channel_mask(char *_optarg, channel_mask_t* channel_mask)
{
    char *channel_mask_token = strtok(_optarg, ",");
    uint32_t mask = 0;

    while (channel_mask_token != NULL) {
        for (int i = 0; i < CHANNEL_MASKS_SIZE; i++) {
            if (!(strcmp(channel_masks[i].name, channel_mask_token))) {
                mask |= channel_masks[i].val;
            }
        }

        channel_mask_token = strtok(NULL, ",");
    }

    *channel_mask = mask;

    return 0;
}

int subcmd_convert(char *arg)
{
    char *endptr = NULL;
    float num = strtof(arg, &endptr);

    if (num >= -1.0f && num <= 1.0f) {
        printf(
                "Signed 8-bit PCM:    %d\n"
                "Signed 16-bit PCM:   %d\n"
                "Signed 24-bit PCM:   %d\n"
                "Signed 32-bit PCM:   %d\n"
                "Unsigned 8-bit PCM:  %d\n"
                "Unsigned 16-bit PCM: %d\n"
                "Unsigned 24-bit PCM: %d\n"
                "Unsigned 32-bit PCM: %d\n",
                convert_double_to_pcm_8bit_signed(num),
                convert_double_to_pcm_16bit_signed(num),
                convert_double_to_pcm_24bit_signed(num),
                convert_double_to_pcm_32bit_signed(num),
                convert_double_to_pcm_8bit_unsigned(num),
                convert_double_to_pcm_16bit_unsigned(num),
                convert_double_to_pcm_24bit_unsigned(num),
                convert_double_to_pcm_32bit_unsigned(num)
              );
        return 0;
    }

    int16_t num_int16 = (int16_t) num;
    if (num >= INT16_MIN && num <= INT16_MAX) {
        printf(
                "A-law:  %d\n"
                "Mu-law: %d\n",
                convert_pcm_16bit_signed_to_a_law(num_int16),
                convert_pcm_16bit_signed_to_mu_law(num_int16)
              );
        return 0;
    }

    fprintf(stderr, "ERROR: Value is not between -1 and +1 or between %d and %d", INT16_MIN, INT16_MAX);

    return 1;
}

int get_options(int argc, char **argv, swavgen_config_t *config)
{
    if (argc == 1) {
        fprintf(stdout, WELCOME_STR);

        exit(0);
    }

    if (!(strcmp("convert", argv[1]))) {
        if (argc < 3) {
            fprintf(stderr, "ERROR: Please input a value to convert\n");

            return 1;
        }

        return subcmd_convert(argv[2]);
    }

    int c = 0;
    while((c = getopt_long(argc, argv, GETOPT_OPTIONS,
                long_options, NULL)) != -1) {
        switch(c) {
            case 'w':
                CHECK_RET(set_wave_type(optarg, &config->type));
                break;
            case 'e':
                CHECK_RET(set_encoding(optarg, &config->encoding));
                break;
            case 'f':
                config->f = parse_double(optarg);
                config->T = 1.0f / config->f;
                break;
            case 'T':
                config->T = parse_double(optarg);
                config->f = 1 / config->T;
                break;
            case 's':
                config->f_s = parse_uint32_t(optarg);
                break;
            case 'd':
                config->duration = parse_double(optarg);
                break;
            case 'N':
                config->total_number_of_samples = parse_uint64_t(optarg);
                break;
            case 'a':
                config->a = parse_double(optarg);
                break;
            case 'l':
                config->valid_bits = parse_uint8_t(optarg);
                config->bytes_per_sample = (uint8_t) config->valid_bits / 8; // variable is called bytes but it's inputted as bits.
                break;
            case 'r':
                CHECK_RET(set_representation(optarg, &config->representation));
                break;
            case 'c':
                config->channels = parse_uint8_t(optarg);
                break;
            case 'm':
                CHECK_RET(set_channel_mask(optarg, &config->channel_mask));
                break;
            case 'o':
                config->filename = optarg;
                break;
            case 'b':
                config->valid_bits = parse_uint8_t(optarg);
                break;
            case 'p':
                config->approx = parse_uint64_t(optarg);
                break;
            case 'u':
                CHECK_RET(set_note(optarg, (&config->note)));
                config->f = config->note;
                break;
            case 'S':
                config->seed = parse_uint32_t(optarg);
                break;
            case 'P':
                config->phase_deg = parse_double(optarg);
                config->phase_rad = config->phase_deg * M_PI / 180;
                break;
            case 'R':
                config->raw = true;
                break;
            case 'L':
                config->limiter = true;
                break;
            case 'C':
                print_channel_masks();
                exit(0);
                break;
            case 'K':
                config->no_list_chunk = true;
                break;
            case 'n':
                config->numerical = true;
                break;
            case 'x':
                config->extensible = true;
                break;
            case 'q':
                config->quiet = true;
                break;
            case 'v':
                printf(VERSION_STR);
                exit(0);
                break;
            case 'h':
                print_help();
                exit(0);
                break;
            case '?':
            default:
                return 1;
        }
    }

    /* Need to check if valid bits are not more than 8 * bytes_per_sample
     * Also need to check if settings are used that require the extenisble option
     * */
    if (config->valid_bits > config->bytes_per_sample * 8) {
        fprintf(stderr, "ERROR: Valid bits must not be more than the bits per sample\n");

        return 1;
    }

    if (config->channel_mask != 0 && config->extensible == 0) {
        fprintf(stderr, "ERROR: If using channel masks, the extensible format must be enabled with '-x' or '--extensible'\n");

        return 1;
    }

    /* Allow for total_number_of_samples overrides */
    if (config->total_number_of_samples == 0) {
        config->total_number_of_samples = (size_t) (config->f_s * config->duration * config->channels);
    }

    /* Calculate sample offset */
    if (config->phase_deg  != 0) {
        // TODO: truncation good enough or should it be +1?
        config->sample_offset = (size_t) (config->f_s * config->phase_rad / (2 * M_PI * config->f));
    }

    return 0;
}

int set_functions(swavgen_config_t *config)
{
    if (config->approx == 0) {
        switch (config->type) {
            case SINE:
                config->eqn = &eqn_sine;
                break;
            case SQUARE:
                config->eqn = &eqn_square;
                break;
            case TRIANGLE:
                config->eqn = &eqn_triangle;
                break;
            case SAW:
                config->eqn = &eqn_saw;
                break;
            case RANDOM:
                config->eqn = &eqn_random;
                break;
            default:
                fprintf(stderr, "ERROR: Wave type '%c' not implemented\n", config->type);

                return 1;
        }
    } else {
        switch (config->type) {
            case SINE:
                config->eqn = &eqn_sine;
                break;
            case SQUARE:
                config->eqn = &eqn_square_approx;
                break;
            case TRIANGLE:
                config->eqn = &eqn_triangle_approx;
                break;
            case SAW:
                config->eqn = &eqn_saw_approx;
                break;
            case RANDOM:
                config->eqn = &eqn_random;
                config->comment_code = COMMENT_RANDOM_APPROX;
                break;
            default:
                fprintf(stderr, "ERROR: Wave type '%c' not implemented\n", config->type);

                return 1;
        }
    }

    switch (config->encoding) {
        case WAVE_FORMAT_PCM:
            config->set_header = &set_header_pcm;
            config->write = &write_pcm;
            config->encode = &encode_pcm;
            break;
        case WAVE_FORMAT_IEEE_FLOAT:
            config->set_header = &set_header_ieee_float;
            config->write = &write_non_pcm;
            config->encode = &encode_ieee_float;
            break;
        case WAVE_FORMAT_ALAW:
            config->set_header = &set_header_a_law;
            config->write = &write_non_pcm;
            config->encode = &encode_companding;
            break;
        case WAVE_FORMAT_MULAW:
            config->set_header = &set_header_mu_law;
            config->write = &write_non_pcm;
            config->encode = &encode_companding;
            break;
        case WAVE_FORMAT_EXTENSIBLE:
            break;
        default:
            fprintf(stderr, "ERROR: Encoding '%d' not implemented\n", config->encoding);

            return 1;
    }

    if (config->extensible) {
        config->set_header = &set_header_extensible;
        config->write = &write_extensible;
    }

    if (config->raw) {
        config->write = &write_raw;
    }

    if (config->representation == UNSIGNED && config->bytes_per_sample != 1) {
        config->comment_code = COMMENT_WAV_UNISGNED_PCM;
    }

    if (config->encoding == WAVE_FORMAT_PCM && config->type == SAW && config->approx != 0) {
        config->comment_code = COMMENT_SAW_APPROX_PCM;
    }

    return 0;
}

void wave_generator(swavgen_config_t *config, double **samples)
{
    *samples = calloc(config->total_number_of_samples, sizeof(double));

    for (size_t n = 0 + config->sample_offset; n < config->total_number_of_samples + config->sample_offset; n++) {
        (*samples)[n - config->sample_offset] = config->eqn(config, n, (size_t) NULL);
    }
}

static inline double eqn_sine(swavgen_config_t *config, size_t n, size_t k)
{
    (void) k; // unused

    // a * sine(2pi * f * n / (f_s * ch))
    return config->a * sin(2 * M_PI * config->f * (double) n / (config->f_s * config->channels));
}

static inline double eqn_square(swavgen_config_t *config, size_t n, size_t k)
{
    (void) k; // unused

    // a * sgn(sine(2pi * f * n / (f_s * ch)))
    return config->a * (double) sgn(sin(2 * M_PI * config->f * (double) n / (config->f_s * config->channels)));
}

/* Two implementations unsure which one is better */
static inline double eqn_triangle(swavgen_config_t *config, size_t n, size_t k)
{
    (void) k; // unused

    // (2 * a / pi) * asin(sin(2 * pi * f * n / (f_s * ch)))
    return (2 * config->a / M_PI) * asin(sin(2 * M_PI * config->f * (double) n / (config->f_s * config->channels)));
    /* return config->a * (4 * fabs(((double)config->f * n / (config->f_s * config->channels)) - (int)(((double)config->f * n / (config->f_s * config->channels)) + 0.5f )) - 1); */
}

/* Two implementations unsure which one is better */
static inline double eqn_saw(swavgen_config_t *config, size_t n, size_t k)
{
    (void) k; // unused

    // a * (2 * (( f * n / (f_s * channels)) - (0.5f + ( f * n / (f_s * channels)))));
    return config->a * (2 * (((double) config->f * (double) n / (config->f_s * config->channels)) - (int) (0.5f + ((double) config->f * (double) n / (config->f_s * config->channels)))));
    /* return config->a * (((double)config->f * n / (config->f_s * config->channels)) - (int)((double)config->f * n / (config->f_s * config->channels))); */
}

static inline double eqn_random(swavgen_config_t *config, size_t n, size_t k)
{
    (void) n; // unused
    (void) k;

    srand(config->seed);

    return (2 * (double) rand() / RAND_MAX) - 1;
}

void wave_generator_approx(swavgen_config_t *config, double **samples)
{
    *samples = calloc(config->total_number_of_samples, sizeof(double));

    for (uint64_t k = 1; k <= config->approx; k++) {
        for (size_t n = 0 + config->sample_offset; n < config->total_number_of_samples + config->sample_offset; n++) {
            (*samples)[n - config->sample_offset] += config->eqn(config, n, k);
        } 
    }
}

static inline double eqn_square_approx(swavgen_config_t *config, size_t n, size_t k)
{
    // TODO: wikipedia says it's k-1 ??
    return config->a * sin(2 * M_PI * (2 * (double) k + 1) * config->f * (double) n / (config->f_s * config->channels)) / (2 * (double) k + 1);
}

static inline double eqn_triangle_approx(swavgen_config_t *config, size_t n, size_t k)
{
    //TODO: FIX: return config->a * 8 / pow(M_PI, 2) * (pow(-1, (double) k) / pow((double) n, 2)) * (sin(2 * M_PI * config->f * (double)n ));
    return config->a * 8 * pow(-1, (double) k) * sin(2 * M_PI * (2 * (double) k + 1) * config->f * (double) n / (config->f_s * config->channels)) / pow((2 * (double) k + 1) * M_PI, 2);
}

static inline double eqn_saw_approx(swavgen_config_t *config, size_t n, size_t k)
{
    return -2 * config->a * pow(-1, (double) k) * sin(2 * M_PI * (double) k * config->f * (double) n / (config->f_s * config->channels)) / ((double) k * M_PI);
}

static inline void limiter(double **samples, size_t N)
{
    for (size_t n = 0; n < N; n++) {
        if ((*samples)[n] > 1.0f) {
            (*samples)[n] = 1.0f;
        }

        if ((*samples)[n] < -1.0f) {
            (*samples)[n] = -1.0f;
        }
    }
}

static inline int8_t sgn(double x)
{
    return x >= 0 ? 1 : -1;
}

DEFINE_FPRINTFS_PCM(8, signed, "%hhd", int8_t)   // fprintfs_pcm_8bit_signed() 
DEFINE_FPRINTFS_PCM(16,signed, "%hd",  int16_t)  // fprintfs_pcm_16bit_signed()
DEFINE_FPRINTFS_PCM(24,signed, "%d",   int32_t)  // fprintfs_pcm_24bit_signed()
DEFINE_FPRINTFS_PCM(32,signed, "%d",   int32_t)  // fprintfs_pcm_32bit_signed()
DEFINE_FPRINTFS_PCM(8, unsigned, "%hhu", int8_t)  // fprintfs_pcm_8bit_unsigned()
DEFINE_FPRINTFS_PCM(16,unsigned, "%hu",  int16_t) // fprintfs_pcm_16bit_unsigned()
DEFINE_FPRINTFS_PCM(24,unsigned, "%u",   int32_t) // fprintfs_pcm_24bit_unsigned()
DEFINE_FPRINTFS_PCM(32,unsigned, "%u",   int32_t) // fprintfs_pcm_32bit_unsigned()

DEFINE_CONVERTER_PCM_SIGNED(8)  // convert_double_to_pcm_8bit_signed()
DEFINE_CONVERTER_PCM_SIGNED(16) // convert_double_to_pcm_16bit_signed()
DEFINE_CONVERTER_PCM_SIGNED(32) // convert_double_to_pcm_32bit_signed()

DEFINE_CONVERTER_PCM_UNSIGNED(8)  // convert_double_to_pcm_8bit_unsigned()
DEFINE_CONVERTER_PCM_UNSIGNED(16) // convert_double_to_pcm_16bit_unsigned()
DEFINE_CONVERTER_PCM_UNSIGNED(32) // convert_double_to_pcm_32bit_unsigned()

/* Different from the rest due to actual variable type and not needing to account for overflow */
static inline int32_t convert_double_to_pcm_24bit_signed(double sample)
{
    if (sample >= 0) {
        return (int32_t) (INT24_MAX * sample);
    } else {
        return (int32_t) (INT24_MIN * sample);
    }
}

static inline uint32_t convert_double_to_pcm_24bit_unsigned(double sample)
{
    if (sample >= 0) {
        return (uint32_t) (((UINT24_MAX - 1) * 0.5 * sample) + (UINT24_MAX + 1) * 0.5);
    } else {
        return (uint32_t) (((UINT24_MAX - 1) * 0.5 * sample) + (UINT24_MAX - 1) * 0.5);
    }
}

void set_header_pcm(swavgen_config_t *config, riff_chunk_t *riff_chunk, fmt_chunk_t *fmt_chunk, fact_chunk_t* fact_chunk, data_chunk_t* data_chunk)
{
    (void) fact_chunk;

    /* RIFF Chunk */
    memcpy(riff_chunk->chunkID, "RIFF", 4);
    memcpy(riff_chunk->waveID, "WAVE", 4);

    /* Format Chunk */
    memcpy(fmt_chunk->chunkID, "fmt ", 4);
    fmt_chunk->chunk_size = 16;
    fmt_chunk->wFormatTag = (uint16_t) config->encoding;
    fmt_chunk->nChannels = config->channels;
    fmt_chunk->nSamplesPerSec = config->f_s;
    fmt_chunk->nAvgBytesPerSec = config->f_s * config->channels * config->bytes_per_sample;
    fmt_chunk->nBlockAlign = config->channels * config->bytes_per_sample;
    fmt_chunk->wBitsPerSample = (uint32_t) 8 * config->bytes_per_sample;

    /* Data Chunk */
    memcpy(data_chunk->chunkID, "data", 4);
    data_chunk->chunk_size = (uint32_t) (config->bytes_per_sample * config->total_number_of_samples);

    if (data_chunk->chunk_size % 2 != 0) {
        config->padding = 1;
    }
}

int encode_pcm(swavgen_config_t *config, double *samples, void **encoded_samples)
{
    switch (config->representation) {
        case SIGNED:

            switch (config->bytes_per_sample) {
                case 1:
                    encode_pcm_8bit_signed(config, samples, encoded_samples);
                    config->fprintfs = &fprintfs_pcm_8bit_signed;
                    break;
                case 2:
                    encode_pcm_16bit_signed(config, samples, encoded_samples);
                    config->fprintfs = &fprintfs_pcm_16bit_signed;
                    break;
                case 3:
                    encode_pcm_24bit_signed(config, samples, encoded_samples);
                    config->fprintfs = &fprintfs_pcm_24bit_signed;
                    break;
                case 4:
                    encode_pcm_32bit_signed(config, samples, encoded_samples);
                    config->fprintfs = &fprintfs_pcm_32bit_signed;
                    break;
                default:
                    fprintf(stderr, "ERROR: Sample bits must be 8, 16, 24, or 32 for PCM. Please specify with '-l' or '--sample-length'\n");

                    return 1;
            }

            break;
        case UNSIGNED:

            switch (config->bytes_per_sample) {
                case 1:
                    encode_pcm_8bit_unsigned(config, samples, encoded_samples);
                    config->fprintfs = &fprintfs_pcm_8bit_unsigned;
                    break;
                case 2:
                    encode_pcm_16bit_unsigned(config, samples, encoded_samples);
                    config->fprintfs = &fprintfs_pcm_16bit_unsigned;
                    break;
                case 3:
                    encode_pcm_24bit_unsigned(config, samples, encoded_samples);
                    config->fprintfs = &fprintfs_pcm_24bit_unsigned;
                    break;
                case 4:
                    encode_pcm_32bit_unsigned(config, samples, encoded_samples);
                    config->fprintfs = &fprintfs_pcm_32bit_unsigned;
                    break;
                default:
                    fprintf(stderr, "ERROR: Sample bits must be 8, 16, 24, or 32 for PCM. Please specify with '-l' or '--sample-length'\n");

                    return 1;
            }

            break;
        default:
            fprintf(stderr, "ERROR: Representation not implemented. Please specify either 'signed' or 'unsigned' with '-r' or '--representation'\n");

            return 1;
    }

    return 0;
}

DEFINE_ENCODER_PCM_SIGNED(8)  // encode_pcm_8bit_signed()
DEFINE_ENCODER_PCM_SIGNED(16) // encode_pcm_16bit_signed()
DEFINE_ENCODER_PCM_SIGNED(32) // encode_pcm_32bit_signed() 
                           
DEFINE_ENCODER_PCM_UNSIGNED(8)  // encode_pcm_8bit_unsigned()
DEFINE_ENCODER_PCM_UNSIGNED(16) // encode_pcm_16bit_unsigned()
DEFINE_ENCODER_PCM_UNSIGNED(32) // encode_pcm_32bit_unsigned()
                           
void encode_pcm_24bit_signed(swavgen_config_t *config, double *samples, void **encoded_samples)
{
    *encoded_samples = (int32_t*) calloc(config->total_number_of_samples, sizeof(int32_t));

    for (size_t n = 0; n < config->total_number_of_samples; n++) {
        ((int32_t*) *encoded_samples)[n] = convert_double_to_pcm_24bit_signed(samples[n]);
    }
}

void encode_pcm_24bit_unsigned(swavgen_config_t *config, double *samples, void **encoded_samples)
{
    *encoded_samples = (uint32_t*) calloc(config->total_number_of_samples, sizeof(uint32_t));

    for (size_t n = 0; n < config->total_number_of_samples; n++) {
        ((uint32_t*) *encoded_samples)[n] = convert_double_to_pcm_24bit_unsigned(samples[n]);
    }
}

void set_header_ieee_float(swavgen_config_t *config, riff_chunk_t *riff_chunk, fmt_chunk_t *fmt_chunk, fact_chunk_t* fact_chunk, data_chunk_t* data_chunk)
{
    /* RIFF Chunk */
    memcpy(riff_chunk->chunkID, "RIFF", 4);
    memcpy(riff_chunk->waveID, "WAVE", 4);

    /* Format Chunk */
    memcpy(fmt_chunk->chunkID, "fmt ", 4);
    fmt_chunk->chunk_size = 18;
    fmt_chunk->wFormatTag = (uint16_t) config->encoding;
    fmt_chunk->nChannels = config->channels;
    fmt_chunk->nSamplesPerSec = config->f_s;
    fmt_chunk->nAvgBytesPerSec = config->f_s * config->channels * config->bytes_per_sample;
    fmt_chunk->nBlockAlign = config->channels * config->bytes_per_sample;
    fmt_chunk->wBitsPerSample = 8 * config->bytes_per_sample;
    fmt_chunk->cbSize = 0;

    /* Fact Chunk */
    memcpy(fact_chunk->chunkID, "fact", 4);
    fact_chunk->chunk_size = 4;
    fact_chunk->dwSampleLength = (uint32_t) config->total_number_of_samples;

    /* Data Chunk */
    memcpy(data_chunk->chunkID, "data", 4);
    data_chunk->chunk_size = (uint32_t) (config->bytes_per_sample * config->total_number_of_samples);

    if (data_chunk->chunk_size % 2 != 0) {
        config->padding = 1;
    }
}

int fprintfs_ieee_float_32bit(FILE *file, void *encoded_samples, size_t n)
{
    return fprintf(file, "%f\n", ((float*) encoded_samples)[n]);
}

int fprintfs_ieee_float_64bit(FILE *file, void *encoded_samples, size_t n)
{
    return fprintf(file, "%lf\n", ((double*) encoded_samples)[n]);
}

int encode_ieee_float(swavgen_config_t *config, double *samples, void **encoded_samples)
{
    switch (config->bytes_per_sample) {
        case 4:
            encode_ieee_float_32bit(config, samples, encoded_samples);
            config->fprintfs = &fprintfs_ieee_float_32bit;
            break;
        case 8:
            encode_ieee_float_64bit(config, samples, encoded_samples);
            config->fprintfs = &fprintfs_ieee_float_64bit;
            break;
        default:
            fprintf(stderr, "ERROR: Sample bits must be 32 or 64 for float format. Please specify with '-l' or '--sample-length'\n");

            return 1;
    }

    return 0;
}

void encode_ieee_float_32bit(swavgen_config_t *config, double *samples, void **encoded_samples)
{
    *encoded_samples = (float*) calloc(config->total_number_of_samples, sizeof(float));

    for (size_t n = 0; n < config->total_number_of_samples; n++) {
        ((float*) *encoded_samples)[n] = (float) samples[n];
    }
}

void encode_ieee_float_64bit(swavgen_config_t *config, double *samples, void **encoded_samples)
{
    *encoded_samples = (double*) calloc(config->total_number_of_samples, sizeof(double));

    for (size_t n = 0; n < config->total_number_of_samples; n++) {
        ((double*) *encoded_samples)[n] = samples[n];
    }
}

void set_header_a_law(swavgen_config_t *config, riff_chunk_t *riff_chunk, fmt_chunk_t *fmt_chunk, fact_chunk_t* fact_chunk, data_chunk_t* data_chunk)
{
    /* RIFF Chunk */
    memcpy(riff_chunk->chunkID, "RIFF", 4);
    memcpy(riff_chunk->waveID, "WAVE", 4);

    /* Format Chunk */
    memcpy(fmt_chunk->chunkID, "fmt ", 4);
    fmt_chunk->chunk_size = 18;
    fmt_chunk->wFormatTag = (uint16_t) config->encoding;
    fmt_chunk->nChannels = config->channels;
    fmt_chunk->nSamplesPerSec = config->f_s;
    fmt_chunk->nAvgBytesPerSec = config->f_s * config->channels * config->bytes_per_sample; // 8 bit data
    fmt_chunk->nBlockAlign = config->channels * config->bytes_per_sample;
    fmt_chunk->wBitsPerSample = 8 * config->bytes_per_sample;
    fmt_chunk->cbSize = 0;

    /* Fact Chunk */
    memcpy(fact_chunk->chunkID, "fact", 4);
    fact_chunk->chunk_size = 4;
    fact_chunk->dwSampleLength = (uint32_t) config->total_number_of_samples;

    /* Data Chunk */
    memcpy(data_chunk->chunkID, "data", 4);
    data_chunk->chunk_size = (uint32_t) (config->bytes_per_sample * config->total_number_of_samples);

    if (data_chunk->chunk_size % 2 != 0) {
        config->padding = 1;
    }
}

int fprintfs_companding(FILE *file, void *encoded_samples, size_t n)
{
    return fprintf(file, "%hhd\n", ((int8_t*) encoded_samples)[n]);
}

int encode_companding(swavgen_config_t *config, double *samples, void **encoded_samples)
{
    switch (config->encoding) {
        case WAVE_FORMAT_ALAW:
            encode_a_law(config, samples, encoded_samples);
            config->fprintfs = &fprintfs_companding;
            break;
        case WAVE_FORMAT_MULAW:
            encode_mu_law(config, samples, encoded_samples);
            config->fprintfs = &fprintfs_companding;
            break;
        case WAVE_FORMAT_PCM:
        case WAVE_FORMAT_IEEE_FLOAT:
        case WAVE_FORMAT_EXTENSIBLE:
        default:
            return 1;
    }

    if (config->bytes_per_sample != 1) {
        fprintf(stderr, "Program defaulted to 8 sample bits. No other option available for A-law/Mu-law\n");
        config->bytes_per_sample = 1;
    }

    return 0;
}

/* A-law and Mu-law implementations were adapted from, and tested with, the
 * ITU-T Software Tools Library (STL) <https://github.com/openitu/STL> in
 * Recommendation ITU-T G.191 "Software tools for speech and audio coding standardization"
 * <http://itu.int/ITU-T/G.191> */
int8_t convert_pcm_16bit_signed_to_a_law(int16_t x)
{
    int16_t ix, exp;
    int8_t out;

    ix = x < 0          /* 0 <= ix < 2048 */
        ? (~x) >> 4     /* 1's complement for negative values */
        : (x) >> 4;

    /* Do more, if exponent > 0 */
    if (ix > 15) {              /* exponent=0 for ix <= 15 */
        exp = 1;                /* first step: */
        while (ix > 16 + 15) {  /* find mantissa and exponent */
            ix >>= 1;
            exp++;
        }
        ix -= 16;               /* second step: remove leading '1' */
        ix += exp << 4;         /* now compute encoded value */
    }

    if (x >= 0) ix |= (0x0080);      /* add sign bit */
    out = (int8_t) (ix ^ (0x0055));  /* toggle even bits */

    return out;
}

void encode_a_law(swavgen_config_t *config, double *samples, void **encoded_samples)
{
    int16_t pcm_sample;
    *encoded_samples = (int8_t*) calloc(config->total_number_of_samples, sizeof(int8_t));

    for (size_t n = 0; n < config->total_number_of_samples; n++) {
        pcm_sample = convert_double_to_pcm_16bit_signed(samples[n]);
        ((int8_t*) *encoded_samples)[n] = convert_pcm_16bit_signed_to_a_law(pcm_sample);
    }
}

void set_header_mu_law(swavgen_config_t *config, riff_chunk_t *riff_chunk, fmt_chunk_t *fmt_chunk, fact_chunk_t* fact_chunk, data_chunk_t* data_chunk)
{
    /* RIFF Chunk */
    memcpy(riff_chunk->chunkID, "RIFF", 4);
    memcpy(riff_chunk->waveID, "WAVE", 4);

    /* Format Chunk */
    memcpy(fmt_chunk->chunkID, "fmt ", 4);
    fmt_chunk->chunk_size = 18;
    fmt_chunk->wFormatTag = (uint16_t) config->encoding;
    fmt_chunk->nChannels = config->channels;
    fmt_chunk->nSamplesPerSec = config->f_s;
    fmt_chunk->nAvgBytesPerSec = config->f_s * config->channels * config->bytes_per_sample;
    fmt_chunk->nBlockAlign = config->channels * config->bytes_per_sample;
    fmt_chunk->wBitsPerSample = 8 * config->bytes_per_sample;
    fmt_chunk->cbSize = 0;

    /* Fact Chunk */
    memcpy(fact_chunk->chunkID, "fact", 4);
    fact_chunk->chunk_size = 4;
    fact_chunk->dwSampleLength = (uint32_t) config->total_number_of_samples;

    /* Data Chunk */
    memcpy(data_chunk->chunkID, "data", 4);
    data_chunk->chunk_size = (uint32_t) (config->bytes_per_sample * config->total_number_of_samples);

    if (data_chunk->chunk_size % 2 != 0) {
        config->padding = 1;
    }
}

/* A-law and Mu-law implementations were adapted from, and tested with, the
 * ITU-T Software Tools Library (STL) <https://github.com/openitu/STL> in
 * Recommendation ITU-T G.191 "Software tools for speech and audio coding standardization"
 * <http://itu.int/ITU-T/G.191> */
int8_t convert_pcm_16bit_signed_to_mu_law(int16_t x)
{
    int16_t segment;                  /* segment (Table 2/G711, column 1) */
    int16_t out;
    int16_t low_nibble, high_nibble;  /* low/high nibble of log companded sample */

    /* Change from 14 bit left justified to 14 bit right justified.
     * Compute absolute value; adjust for easy processing */

    /* Compute 1's complement */
    short absval = x < 0 ? ((~x) >> 2) + 33 : (x >> 2) + 33; /* Absolute value */
    /* 33 is the difference value between the thresholds for A-law and u-law. */

    if (absval > (0x1FFF)) absval = (0x1FFF); /* limit to < 8192 */

    /* Determination of sample's segment */
    int16_t temp = absval >> 6;
    segment = 1;

    while (temp != 0) {
        segment++;
        temp >>= 1;
    }

    /* Mounting the high-nibble of the log-PCM sample */
    high_nibble = (0x0008) - segment;

    /* Mounting the low-nibble of the log PCM sample. Right shift of mantissa and masking away the leading '1' */
    low_nibble = (absval >> segment) & (0x000F);
    low_nibble = (0x000F) - low_nibble;

    /* Joining the high-nibble and the low-nibble of the log PCM sample */
    out = (int16_t) ((high_nibble << 4) | low_nibble);

    /* Add sign bit */
    if (x >= 0) out = out | (0x0080);

    return (int8_t) out;
}

void encode_mu_law(swavgen_config_t *config, double *samples, void **encoded_samples)
{
    int16_t pcm_sample;
    *encoded_samples = (int8_t*) calloc(config->total_number_of_samples, sizeof(int8_t));

    for (size_t n = 0; n < config->total_number_of_samples; n++) {
        pcm_sample = convert_double_to_pcm_16bit_signed(samples[n]);
        ((int8_t*) *encoded_samples)[n] = convert_pcm_16bit_signed_to_mu_law(pcm_sample);
    }
}

void set_header_extensible(swavgen_config_t *config, riff_chunk_t *riff_chunk, fmt_chunk_t *fmt_chunk, fact_chunk_t* fact_chunk, data_chunk_t* data_chunk)
{
    /* RIFF Chunk */
    memcpy(riff_chunk->chunkID, "RIFF", 4);
    memcpy(riff_chunk->waveID, "WAVE", 4);

    /* Format Chunk */
    memcpy(fmt_chunk->chunkID, "fmt ", 4);
    fmt_chunk->chunk_size = 40;
    fmt_chunk->wFormatTag = WAVE_FORMAT_EXTENSIBLE;
    fmt_chunk->nChannels = config->channels;
    fmt_chunk->nSamplesPerSec = config->f_s;
    fmt_chunk->nAvgBytesPerSec = config->f_s * config->channels * config->bytes_per_sample;
    fmt_chunk->nBlockAlign = config->channels * config->bytes_per_sample;
    fmt_chunk->wBitsPerSample = 8 * config->bytes_per_sample;
    fmt_chunk->cbSize = 22;
    fmt_chunk->wValidBitsPerSample = config->valid_bits;
    fmt_chunk->dwChannelMask = config->channel_mask; // from 0 to 4 294 967 295
    memcpy(fmt_chunk->SubFormat, "xx\x00\x00\x00\x00\x10\x00\x80\x00\x00\xAA\x00\x38\x9B\x71", 16); // xx gets replaced with the next line.
    memcpy(fmt_chunk->SubFormat, &config->encoding, 2);

    /* Fact Chunk */
    memcpy(fact_chunk->chunkID, "fact", 4);
    fact_chunk->chunk_size = 4;
    fact_chunk->dwSampleLength = (uint32_t) config->total_number_of_samples;

    /* Data Chunk */
    memcpy(data_chunk->chunkID, "data", 4);
    data_chunk->chunk_size = (uint32_t) (config->bytes_per_sample * config->total_number_of_samples);

    if (data_chunk->chunk_size % 2 != 0) {
        config->padding = 1;
    }
}

int fwrite_samples(FILE *file, void *encoded_samples, swavgen_config_t *config)
{
    if (!config->numerical) {
        if (config->bytes_per_sample == 3) {
            int32_t val;

            for (size_t n = 0; n < config->total_number_of_samples; n++) {
                val = ((int32_t*) encoded_samples)[n];
                CHECK_WRITE(fwrite(&val, 3, 1, file), 1);
            }
        } else {
            CHECK_WRITE(fwrite(encoded_samples, config->total_number_of_samples * config->bytes_per_sample, 1, file), 1);
        }
    } else {
        for (size_t n = 0; n < config->total_number_of_samples; n++) {
            config->fprintfs(file, encoded_samples, n); // TODO: Error check?
        }
    }

    return 0;
}

int write_pcm(swavgen_config_t *config, FILE *file, void *encoded_samples, riff_chunk_t *riff_chunk, fmt_chunk_t *fmt_chunk, fact_chunk_t* fact_chunk, data_chunk_t* data_chunk, list_info_chunk_t *list_info_chunk)
{
    (void) fact_chunk;

    /* Calculating the unused format chunk members to fix the effect of padding */
    size_t unused_fmt_chunk = sizeof(fmt_chunk->cbSize) + sizeof(fmt_chunk->wValidBitsPerSample) + sizeof(fmt_chunk->dwChannelMask) + sizeof(fmt_chunk->SubFormat);

    size_t used_fmt_chunk = sizeof(*fmt_chunk) - unused_fmt_chunk;

    riff_chunk->chunk_size = (uint32_t) (sizeof(riff_chunk->waveID) + used_fmt_chunk + sizeof(*data_chunk) + (config->total_number_of_samples * config->bytes_per_sample) + config->padding);

    if (config->no_list_chunk) {
        riff_chunk->chunk_size += sizeof(*list_info_chunk);
    }

    CHECK_WRITE(fwrite(riff_chunk, sizeof(riff_chunk_t), 1, file), 1);
    CHECK_WRITE(fwrite(fmt_chunk,  used_fmt_chunk,  1, file), 1);
    CHECK_WRITE(fwrite(data_chunk, sizeof(data_chunk_t), 1, file), 1);
    CHECK_RET(fwrite_samples(file, encoded_samples, config));

    if (config->padding) {
        uint8_t padding = 0;
        CHECK_WRITE(fwrite(&padding, sizeof(padding), 1, file), 1);
    }

    if (config->no_list_chunk) {
        CHECK_WRITE(fwrite(list_info_chunk, sizeof(list_info_chunk_t), 1, file), 1);
    }

    return 0;
}

int write_non_pcm(swavgen_config_t *config, FILE *file, void *encoded_samples, riff_chunk_t *riff_chunk, fmt_chunk_t *fmt_chunk, fact_chunk_t* fact_chunk, data_chunk_t* data_chunk, list_info_chunk_t *list_info_chunk)
{
    /* Calculating the unused format chunk members to fix the effect of padding */
    size_t unused_fmt_chunk = sizeof(fmt_chunk->wValidBitsPerSample) + sizeof(fmt_chunk->dwChannelMask) + sizeof(fmt_chunk->SubFormat);

    size_t used_fmt_chunk = sizeof(*fmt_chunk) - unused_fmt_chunk;

    riff_chunk->chunk_size = (uint32_t) (sizeof(riff_chunk->waveID) + used_fmt_chunk + sizeof(*fact_chunk) + sizeof(*data_chunk) + (config->total_number_of_samples * config->bytes_per_sample) + config->padding);

    if (config->no_list_chunk) {
        riff_chunk->chunk_size += sizeof(*list_info_chunk);
    }

    CHECK_WRITE(fwrite(riff_chunk, sizeof(riff_chunk_t), 1, file), 1);
    CHECK_WRITE(fwrite(fmt_chunk,  used_fmt_chunk,  1, file), 1);
    CHECK_WRITE(fwrite(fact_chunk, sizeof(fact_chunk_t), 1, file), 1);
    CHECK_WRITE(fwrite(data_chunk, sizeof(data_chunk_t), 1, file), 1);
    CHECK_RET(fwrite_samples(file, encoded_samples, config));

    if (config->padding) {
        uint8_t padding = 0;
        CHECK_WRITE(fwrite(&padding, sizeof(padding), 1, file), 1);
    }

    if (config->no_list_chunk) {
        CHECK_WRITE(fwrite(list_info_chunk, sizeof(list_info_chunk_t), 1, file), 1);
    }

    return 0;
}

int write_extensible(swavgen_config_t *config, FILE *file, void *encoded_samples, riff_chunk_t *riff_chunk, fmt_chunk_t *fmt_chunk, fact_chunk_t* fact_chunk, data_chunk_t* data_chunk, list_info_chunk_t *list_info_chunk)
{
    (void) list_info_chunk;
    riff_chunk->chunk_size = (uint32_t) (sizeof(riff_chunk->waveID) + sizeof(*fmt_chunk) + sizeof(*fact_chunk) + sizeof(*data_chunk) + (config->total_number_of_samples * config->bytes_per_sample) + config->padding);

    if (config->no_list_chunk) {
        riff_chunk->chunk_size += sizeof(*list_info_chunk);
    }

    CHECK_WRITE(fwrite(riff_chunk, sizeof(riff_chunk_t), 1, file), 1);
    CHECK_WRITE(fwrite(fmt_chunk,  sizeof(fmt_chunk_t),  1, file), 1);
    CHECK_WRITE(fwrite(fact_chunk, sizeof(fact_chunk_t), 1, file), 1);
    CHECK_WRITE(fwrite(data_chunk, sizeof(data_chunk_t), 1, file), 1);
    CHECK_RET(fwrite_samples(file, encoded_samples, config));

    if (config->padding) {
        uint8_t padding = 0;
        CHECK_WRITE(fwrite(&padding, sizeof(padding), 1, file), 1);
    }

    if (config->no_list_chunk) {
        CHECK_WRITE(fwrite(list_info_chunk, sizeof(list_info_chunk_t), 1, file), 1);
    }

    return 0;
}

int write_raw(swavgen_config_t *config, FILE *file, void *encoded_samples, riff_chunk_t *riff_chunk, fmt_chunk_t *fmt_chunk, fact_chunk_t* fact_chunk, data_chunk_t* data_chunk, list_info_chunk_t *list_info_chunk)
{
    (void) riff_chunk;
    (void) fmt_chunk;
    (void) fact_chunk;
    (void) data_chunk;
    (void) list_info_chunk;

    CHECK_RET(fwrite_samples(file, encoded_samples, config));

    return 0;
}

DEFINE_GETSTR(wave_type, WAVE_TYPES_SIZE)            // get_wave_typestr()
DEFINE_GETSTR(encoding, ENCODINGS_SIZE)              // get_encodingstr()
DEFINE_GETSTR(representation, REPRESENTATIONS_SIZE)  // get_representationstr()
DEFINE_GETSTR(note, NOTES_SIZE)                      // get_notestr()

const char *get_channel_maskstr(channel_mask_t *channel_mask)
{
    static char str[69] = {0}; // len of longest potential string
    const char comma[2] = ",";
    for (int i = 0; i < CHANNEL_MASKS_SIZE; i++) {
        if (channel_masks[i].val & *channel_mask) {
           strcat(str, channel_masks[i].name);
           strcat(str, comma);
        }
    }

    str[strlen(str) - 1] = '\0'; // remove last comma

    return str;
}

const char* get_commentstr(comment_t *comment)
{
#define X(type, comment) case type: return comment;
    switch(*comment){
        COMMENT_CODES_LIST 
        default: return "None";
    }
#undef X
}

void print_file_details(swavgen_config_t *config)
{
    printf("File Name      : %-10s\n"
           "Wave Type:     : %-10s\n"
           "Size           : %-10llu [Bytes]\n"
           "Duration       : %-10.4f [s]\n"
           "Encoding       : %-10s\n"
           "Sampling Freq. : %-10u [Hz]\n"
           "Tone Freq.     : %-10.3f [Hz]\n"
           "Wave Period    : %-10.4f [ms]\n"
           "Phase          : %-10.4f [deg]\n"
           "Total Samples  : %-10llu\n"
           "Channels       : %-10d\n"
           "Sample Length  : %-10d [bits]\n"
           "Valid Bits     : %-10d [bits]\n",
           config->filename,
           get_wave_typestr(&config->type),
           config->size,
           config->duration,
           get_encodingstr(&config->encoding),
           config->f_s,
           config->f,
           config->T,
           config->phase_deg,
           config->total_number_of_samples,
           config->channels,
           config->valid_bits,
           config->bytes_per_sample * 8);

    printf(config->encoding == WAVE_FORMAT_PCM ? 
           "Representation : %s\n" : "\r",
           get_representationstr(&config->representation));

    printf(config->note != 0.0f ? 
           "Music Note     : %s\n" : "\r",
           get_notestr(&config->note));

    printf(config->limiter ?
            "Limiter        : On\n" : "Limiter        : Off\n");

    printf(config->approx != 0 ? 
           "Approximation  : %lld\n" : "\r",
           config->approx);

    printf(config->extensible == 1 ?
           "Channel Mask   : %s\n" : "\r",
           get_channel_maskstr(&config->channel_mask));

    printf("Comment        : %s\n",
            get_commentstr(&config->comment_code));
}

void print_help(void)
{
    printf("\n"
            "swavgen help\n"
            "\n"
            "Usage,\n"
            "'swavgen [-xqRLvh][options]' to generate a 440 Hz, 1 second, single channel since wave in IEEE float encoding, or\n"
            "'swavgen convert <value> where value is a float between +1 and -1 or an integer between %d and %d\n"
            "\n"
            "Available options are,\n",
            INT16_MIN, INT16_MAX);

#define X(long, arg, short, desc) printf("  -%c, --%-19s %s\n", short, long, desc);
   OPTION_LIST 
#undef X
}

void print_channel_masks(void)
{
    printf("\n"
        "   CHANNEL MASK CODES\n"
        "Front Left            FL\n"
        "Front Right           FR\n"
        "Front Centre          FC\n"
        "Low Frequency         LF\n"
        "Back Left             BL\n"
        "Back Right            BR\n"
        "Front Left Of Centre  FLOC\n"
        "Front Right Of Centre FROC\n"
        "Back Centre           BC\n"
        "Side Left             SL\n"
        "Side Right            SR\n"
        "Top Center            TC\n"
        "Top Front Left        TFL\n"
        "Top Front Center      TFC\n"
        "Top Front Right       TFR\n"
        "Top Back Left         TBL\n"
        "Top Back Center       TBC\n"
        "Top Back Right        TBR\n"
        "Speaker Reserved      SPR\n"
        "\n"
        "Notes:\n"
        "- An all-zero field indicates that channels are mapped to outputs in order\n"
        "- Experimentally it was found that combinations from FL to SR work\n"
        "with headphones, therefore a max of 11 channels can be used with a channel mask.\n"
        "- Channel mask does not affect the number of channels, but if using a channel\n"
        "mask of TC and above, the channels covered by the TC< channel masks will not be\n"
        "played, even though the data is there\n"
        "- Swavgen has not been used on other speaker systems so it is unknown if this\n"
        "changes depending on what the generated wave is played\n");
}

// TODO: Implement more formats like IMA ADPCM, GSM, etc. ADD GitHUB issue for this after merge to main
// TODO: Add tool details to the generated .wav file.
// TODO: add docs with equations nad sources. Maybe have an APPENDIX.md
// TODO: Confirm wave generation
// TODO: flag for no LIST INFO chunk. Also add size of chunks to the main RIFF chunk

int main(int argc, char **argv)
{
    swavgen_config_t config = init_config();
    riff_chunk_t riff_chunk = {0};
    fmt_chunk_t fmt_chunk = {0};
    fact_chunk_t fact_chunk = {0};
    data_chunk_t data_chunk = {0};
    list_info_chunk_t list_info_chunk = init_list_info();

    CHECK_ERR(get_options(argc, argv, &config));

    /* Set the various function pointers */
    CHECK_ERR(set_functions(&config));

    /* Prepare the chunks based on the encoding */
    config.set_header(
            &config,
            &riff_chunk,
            &fmt_chunk,
            &fact_chunk,
            &data_chunk);

    /* Generate wave */
    double *samples = NULL;
    if (!config.approx) {
        wave_generator(&config, &samples);
    } else {
        wave_generator_approx(&config, &samples);
    }

    /* Limit soundwave from 1 to -1 */
    if (config.limiter) {
        limiter(&samples, config.total_number_of_samples);
    }

    /* Encode the samples */
    void *encoded_samples = NULL;
    CHECK_ERR(config.encode(&config, samples, &encoded_samples));

    FILE *file;
    if (!(strcmp(config.filename, "-"))) {
        file = stdout;
    } else {
        if (config.numerical) {
            file = fopen(config.filename, "w");
        } else {
            file = fopen(config.filename, "wb");
        }
    }

    if (!(file)) {
        fprintf(stderr, "ERROR: Could not open file for writing\n");

        return 1;
    }

#ifdef _WIN32
    /* Set stdout to binary mode if on Windows */
    if (file == stdout) {
        _setmode(_fileno(stdout), _O_BINARY);
    }
#endif

    /* Output the chunks */
    CHECK_ERR(config.write(
                &config,
                file,
                encoded_samples,
                &riff_chunk,
                &fmt_chunk,
                &fact_chunk,
                &data_chunk,
                &list_info_chunk)
            );


    if (!config.quiet) {
        /* Final file size */
        config.size = riff_chunk.chunk_size + sizeof(riff_chunk.chunkID);

        print_file_details(&config);
    }

    free(samples);
    free(encoded_samples);

    if (file == stdout) {
        fflush(stdout);
    } else {
        fclose(file);
    }

    return 0;
}
