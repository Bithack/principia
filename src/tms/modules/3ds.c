#include <tms/core/glob.h>
#include <tms/math/glob.h>

#define OBJ_NAME_MAX 32

struct mdl_vert {
    tvec3 pos;
    tvec3 nor;
    tvec2 uv;
};

struct tms_mesh *
load_3ds_model(struct tms_model *model,
               SDL_IOStream *fp, int *status)
{
    uint16_t chunk_id;
    uint32_t chunk_len;
    uint16_t num_items;
    char object_name[OBJ_NAME_MAX];

    struct mdl_vert *vertex_buf = 0;
    uint16_t *index_buf = 0;
    uint16_t base_index;

    size_t num_vertices = 0;
    size_t num_indices = 0;
    size_t sz;

    long filesz;
    SDL_SeekIO(fp, 0, SEEK_END);
    filesz = SDL_TellIO(fp);
    SDL_SeekIO(fp, 0, SEEK_SET);

    while (SDL_TellIO(fp) < filesz) {
        SDL_ReadU16LE(fp, &chunk_id);
        SDL_ReadU32LE(fp, &chunk_len);

        //tms_debugf("chunk id: %x, chunk size: %d", chunk_id, chunk_len);

        switch (chunk_id) {
            case 0x4d4d:
            case 0x3d3d:
                break;

            case 0x4000: { /* object block */
                //tms_debugf("found object chunk");
                int x;
                for (x=0; x<OBJ_NAME_MAX-1; x++) {
                    SDL_ReadIO(fp, &object_name[x], 1);

                    if (object_name[x] == '\0')
                        break;
                }
                object_name[x] = '\0';
                //tms_debugf("object name: %s", object_name);
            } break;

            case 0x4100:
                break;

            case 0x4110: /* vertices list */
                SDL_ReadU16LE(fp, &num_items);

                //tms_debugf("found vertices chunk, num items: %d", num_items);

                tms_assertf(num_vertices == 0, "multiple meshes per model not currently supported");
                num_vertices = num_items;

                sz = model->vertices->size;

                base_index = sz / sizeof(struct mdl_vert);

                if (base_index > 0x7fff) {
                    //tms_infof("WARNING TOO MANY INDICES ----------------------------------------h");
                }
                //tms_infof("base index:%d", base_index);
                tms_gbuffer_realloc(model->vertices, sz + num_items * sizeof(struct mdl_vert));
                vertex_buf = (struct mdl_vert *)(model->vertices->buf+sz);

                for (int x = 0; x < num_items; x++) {
                    uint32_t v;
                    SDL_ReadU32LE(fp, &v);
                    memcpy(&vertex_buf[x].pos.x, &v, sizeof(float));
                    SDL_ReadU32LE(fp, &v);
                    memcpy(&vertex_buf[x].pos.y, &v, sizeof(float));
                    SDL_ReadU32LE(fp, &v);
                    memcpy(&vertex_buf[x].pos.z, &v, sizeof(float));

                    vertex_buf[x].nor = (tvec3){0,0,0};
                }
                break;

            case 0x4120: /* faces list */
                SDL_ReadU16LE(fp, &num_items);
                // tms_debugf("found faces chunk, num items: %d", num_items);
                tms_assertf(num_indices == 0, "face list specified more than once, not supported");
                num_indices = num_items * 3;

                sz = model->indices->size;
                tms_gbuffer_realloc(model->indices, sz+ num_indices * sizeof(uint16_t));
                index_buf = (uint16_t *)(model->indices->buf + sz);

                for (int x = 0; x < num_items; x++) {
                    uint16_t _i[4];
                    for (int n = 0; n < 4; n++)
                        SDL_ReadU16LE(fp, &_i[n]);

                    /* calculate this face's normal and update the vertices */
                    tvec3 a = vertex_buf[_i[0]].pos;
                    tvec3 b = vertex_buf[_i[1]].pos;
                    tvec3 c = vertex_buf[_i[2]].pos;

                    tvec3_sub(&b, &a);
                    tvec3_sub(&c, &a);
                    tvec3_cross(&a, b, c);

                    index_buf[x*3+0] = _i[0] + base_index;
                    index_buf[x*3+1] = _i[1] + base_index;
                    index_buf[x*3+2] = _i[2] + base_index;
                    tvec3_add(&vertex_buf[_i[0]].nor, &a);
                    tvec3_add(&vertex_buf[_i[1]].nor, &a);
                    tvec3_add(&vertex_buf[_i[2]].nor, &a);
                }

                break;

            case 0x4140: /* texture coordinates */
                SDL_ReadU16LE(fp, &num_items);

                // tms_debugf("found uv mapping chunk, num items: %d", num_items);
                tms_assertf(num_vertices != 0, "oops! texture coordinates specified before vertices list, unsupported at this time");
                //tms_assertf(num_items*sizeof(struct mdl_vert) == vertices->size, "number texture coordinates does not match number of vertices");

                for (int x=0; x<num_items; x++) {
                    uint32_t v;
                    SDL_ReadU32LE(fp, &v);
                    memcpy(&vertex_buf[x].uv.x, &v, sizeof(float));
                    SDL_ReadU32LE(fp, &v);
                    memcpy(&vertex_buf[x].uv.y, &v, sizeof(float));
                }

                break;

            default:
                SDL_SeekIO(fp, chunk_len-6, SEEK_CUR);
                break;
        }
    }

    tms_assertf(num_indices > 0, "found no index list in 3ds file");
    tms_assertf(num_vertices > 0, "found no vertices list in 3ds file");

    /* loop through all vertices and normalize the normals */
    for (int x=0; x<num_vertices; x++)
        tvec3_normalize(&vertex_buf[x].nor);

    struct tms_mesh *mesh = tms_model_create_mesh(model);

    mesh->i_start = ((char*)index_buf - model->indices->buf) / 2;// / sizeof(struct mdl_vert);
    mesh->i_count = num_indices;// / sizeof(struct mdl_vert);

    mesh->v_start = ((char*)vertex_buf - model->vertices->buf);
    mesh->v_count = num_vertices;

    //tms_infof("i start %d", ((char*)index_buf - model->indices->buf));

    *status = T_OK;
    return mesh;
}
