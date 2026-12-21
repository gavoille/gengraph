#ifndef GENGRAPH_COMPUT_PRIORITY_QUEUE_H
#define GENGRAPH_COMPUT_PRIORITY_QUEUE_H


#include "../common.h"


// Structure générique de file à priorité, utilisable avec les macros ci-dessous
// Place l'élément le plus petit en premier
#define DeclarePriorityQueue(type) \
  typedef struct PriorityQueue(type) PriorityQueue(type); \
  struct PriorityQueue(type) { \
    DynArr(type) queue; \
    int (* fcmp)(void const * val1, void const * val2, void * extra); \
    void * extra; \
    void const * (* getValue)(void const * data, size_t pos); \
    void (* setValue)(PriorityQueue(void) * pq, size_t pos, void const * val); \
  }
#define PriorityQueue(type) PriorityQueue_ ## type

DeclarePriorityQueue(void);

DeclareDynArr(int);
DeclarePriorityQueue(int);


// Données pour une file à priorité de sommets maintenant leur position dans la file et leur associant un coût flottant
typedef struct {
  int * indices; // position de chaque sommet dans le tableau interne de la file à priorité
  double * costs; // coût de chaque sommet
} pq_extra_ic;


PriorityQueue(int) new_PQIntBasic(int (* fcmp)(void const * val1, void const * val2, void * extra));
PriorityQueue(int) new_PQIntIC(pq_extra_ic * ic);
#define free_PQ(pq_addr) free((pq_addr)->queue.data)

void PQ_Upgrade_(PriorityQueue(void) * pq, size_t pos, void const * val);
void PQ_Downgrade_(PriorityQueue(void) * pq, size_t pos, void const * val);
void PQ_Push_(PriorityQueue(void) * pq, void const * val, size_t itemSize);
void PQ_Pop_(PriorityQueue(void) * pq, size_t itemSize);

#define PQ_Upgrade(pq_addr, pos, val) PQ_Upgrade_((PriorityQueue(void) *)(pq_addr), pos, (typeof(val)[]){ val })
#define PQ_Downgrade(pq_addr, pos, val) PQ_Downgrade_((PriorityQueue(void) *)(pq_addr), pos, (typeof(val)[]){ val })
#define PQ_Push(pq_addr, val) PQ_Push_((PriorityQueue(void) *)(pq_addr), (typeof(val)[]){ val }, sizeof(*(pq_addr)->queue.data))
#define PQ_Pop(pq_addr) PQ_Pop_((PriorityQueue(void) *)(pq_addr), sizeof(*(pq_addr)->queue.data))
#define PQ_Top(pq_addr) ((pq_addr)->queue.data[0])
#define PQ_Empty(pq_addr) ((pq_addr)->queue.len == 0)


#endif
