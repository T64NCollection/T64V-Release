#include "t64v_boot_exchange_m585.h"
#include "t64v_board_buffers_internal.h"
#include "../src/recovered/scene_dispatch_actual_callback.h"
#include "../src/recovered/scene_dispatch_original_encode_producer.h"
#include "../src/recovered/marked_rows.h"
#include <stdlib.h>
#include <string.h>
static void write32(uint8_t *p,uint32_t v)
{
    p[0]=v>>24;p[1]=v>>16;p[2]=v>>8;p[3]=v;
}
int t64v_boot_exchange_init_m585(T64VBootExchangeM585 *e,
    const T64VOriginalSceneInitHead *h,uint32_t previous)
{
    const T64VBoardBuffer r[]={{e,sizeof(*e)},{h,sizeof(*h)}};
    if(!t64v_board_buffers_disjoint(r,2))return -1;
    memcpy(e->encoded_scene,h->encoded_scene,sizeof(e->encoded_scene));
    e->previous_event=previous;return 0;
}
typedef struct {unsigned index,enc,dec;} Slot;
static int prepare(const T64VOriginalSceneNodeGraphInit *g,
    T64VOriginalSceneDispatchComposed *c,Slot slots[4],int decode)
{
    if(g->owner_global!=0x800DEBA8U||g->root_global!=0x800DEBB0U)return -1;
    for(unsigned i=0;i<4;i++){
        uint32_t a=g->block_address[i];
        if((a&3U)||a<0x80270800U||a>0x80400000U-4600U)return -1;
        for(unsigned j=0;j<i;j++)
            if(a<g->block_address[j]+4600U&&g->block_address[j]<a+4600U)return -1;
    }
    c->linked.global_owner_address=g->owner_global;
    c->linked.owner_root=g->owner_next;c->linked.node_count=5;
    uint32_t next=g->owner_next,prev=g->owner_global;unsigned seen=0;
    for(unsigned i=0;i<4;i++){
        unsigned j=0;while(j<4&&g->block_address[j]!=next)j++;
        if(j==4||(seen&(1U<<j)))return -1;
        seen|=1U<<j;const uint8_t *b=g->block[j];
        uint32_t enc=t64v_read_be32(b+8),dec=t64v_read_be32(b+12);
        if(t64v_read_be32(b)!=prev||g->source_table[i]!=dec||
           !((enc==next+16&&dec==next+2308)||(enc==next+2308&&dec==next+16)))return -1;
        slots[i]=(Slot){j,enc-next,dec-next};
        T64VOriginalSceneLinkedNode *n=&c->linked.nodes[i];
        n->address=next;n->next=t64v_read_be32(b+4);
        n->argument1=decode?T64V_ORIGINAL_SCENE_COMPOSED_LINK_SRC+i*T64V_ORIGINAL_SCENE_COMPOSED_NODE_STRIDE:enc;
        n->argument0=decode?T64V_ORIGINAL_SCENE_COMPOSED_LINK_DST+i*T64V_ORIGINAL_SCENE_COMPOSED_NODE_STRIDE:dec;
        for(unsigned k=0;k<573;k++){
            c->node_input[i][k]=t64v_read_be32(b+slots[i].enc+4*k);
            c->node_output[i][k]=t64v_read_be32(b+slots[i].dec+4*k);
        }
        prev=next;next=n->next;
    }
    if(next!=g->root_global||prev!=g->root_previous)return -1;
    c->linked.nodes[4].address=next;return 0;
}
static int exchange(T64VBootExchangeM585 *e,T64VOriginalSceneNodeGraphInit *g,
    const T64VBootWorkerM580 *w,T64VBootWorkerM580 *out,int decode)
{
    const T64VBoardBuffer r[]={{e,sizeof(*e)},{g,sizeof(*g)},{w,sizeof(*w)}};
    if(!t64v_board_buffers_disjoint(r,3))return -1;
    T64VOriginalSceneDispatchComposed *c=calloc(1,sizeof(*c));
    if(!c)return -1;
    Slot slots[4];int rc=-1;
    if(prepare(g,c,slots,decode))goto done;
    memcpy(c->scene_input,e->encoded_scene,sizeof(e->encoded_scene));
    for(unsigned i=0;i<90;i++)c->scene_output[i]=t64v_read_be32(w->scene+4*i);
    c->state.event_word=w->scene_event;c->state.previous_event_word=e->previous_event;
    if(decode){
        if(t64v_original_scene_dispatch_actual_callback(c))goto done;
        for(unsigned i=0;i<90;i++)write32(out->scene+4*i,c->scene_output[i]);
        out->scene_event=c->state.event_word;e->previous_event=c->state.previous_event_word;
    }else{
        if(t64v_original_scene_dispatch_encode_producer(c))goto done;
        memcpy(e->encoded_scene,c->scene_input,sizeof(e->encoded_scene));
    }
    for(unsigned i=0;i<4;i++){
        uint8_t *b=g->block[slots[i].index]+(decode?slots[i].dec:slots[i].enc);
        const uint32_t *words=decode?c->node_output[i]:c->node_input[i];
        for(unsigned k=0;k<573;k++)write32(b+4*k,words[k]);
    }
    rc=0;
done:free(c);return rc;
}
int t64v_boot_consume_m585(T64VBootExchangeM585 *e,T64VOriginalSceneNodeGraphInit *g,T64VBootWorkerM580 *w)
{
    return exchange(e,g,w,w,1);
}
int t64v_boot_produce_m585(T64VBootExchangeM585 *e,T64VOriginalSceneNodeGraphInit *g,const T64VBootWorkerM580 *w)
{
    return exchange(e,g,w,NULL,0);
}

int t64v_boot_graph_snapshot_m605(const T64VBootExchangeM585 *e,
    const T64VOriginalSceneNodeGraphInit *g,const T64VBootWorkerM580 *w,
    T64VOriginalSceneDispatchComposed *out)
{
    const T64VBoardBuffer r[]={{e,sizeof(*e)},{g,sizeof(*g)},{w,sizeof(*w)},{out,sizeof(*out)}};
    if(!t64v_board_buffers_disjoint(r,4))return -1;
    T64VOriginalSceneDispatchComposed *n=calloc(1,sizeof(*n));if(!n)return -1;
    Slot slots[4];int rc=-1;
    if(prepare(g,n,slots,0)||t64v_original_scene_dispatch_linked_prefix(&n->linked))goto done;
    memcpy(n->scene_input,e->encoded_scene,sizeof(n->scene_input));
    for(unsigned i=0;i<90;i++)n->scene_output[i]=t64v_read_be32(w->scene+4*i);
    n->state.event_word=w->scene_event;n->state.previous_event_word=e->previous_event;
    n->state.scene_previous=t64v_read_be16(w->scene+18);
    n->state.scene_current=t64v_read_be16(w->scene+20);
    n->state.scene_next=t64v_read_be16(w->scene+22);
    n->state.supplemental_previous=t64v_read_be16(w->scene+68);
    n->state.supplemental_current=t64v_read_be16(w->scene+70);
    n->state.callback_calls=1;
    *out=*n;rc=0;
done:free(n);return rc;
}

int t64v_boot_import_graph_m712(T64VBootExchangeM585 *e,T64VOriginalSceneNodeGraphInit *g,
    const T64VOriginalSceneDispatchComposed *live)
{
    const T64VBoardBuffer r[]={{e,sizeof(*e)},{g,sizeof(*g)},{live,sizeof(*live)}};
    if(!t64v_board_buffers_disjoint(r,3))return -1;
    T64VOriginalSceneDispatchComposed *shape=calloc(1,sizeof(*shape));
    if(!shape)return T64V_ROM_ERR_MEMORY;
    Slot slots[4];int rc=prepare(g,shape,slots,0);
    const T64VOriginalSceneLinkedPrefix *l=&live->linked;
    if(!rc&&(l->global_owner_address!=g->owner_global||l->owner_root!=g->owner_next||
        l->node_count!=5||l->callback_override_root))rc=-1;
    for(unsigned i=0;!rc&&i<5;i++){
        const T64VOriginalSceneLinkedNode *a=&l->nodes[i],*b=&shape->linked.nodes[i];
        if(a->address!=b->address||a->next!=b->next||a->argument0!=b->argument0||
            a->argument1!=b->argument1||a->callback_override_next)rc=-1;
    }
    free(shape);
    if(rc)return rc;
    for(unsigned i=0;i<4;i++){
        uint8_t *b=g->block[slots[i].index];
        for(unsigned j=0;j<573;j++){
            write32(b+slots[i].enc+4*j,live->node_input[i][j]);
            write32(b+slots[i].dec+4*j,live->node_output[i][j]);
        }
    }
    memcpy(e->encoded_scene,live->scene_input,sizeof e->encoded_scene);
    e->previous_event=live->state.previous_event_word;
    return 0;
}
