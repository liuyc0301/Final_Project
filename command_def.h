#ifndef COMMAND_DEF_H_INCLUDED
#define COMMAND_DEF_H_INCLUDED

extern int next_batch_id;

typedef struct Batch{
    int id;
    int qty;
    int unit_cost;
    struct Batch *next;
}Batch;

typedef struct Product{
    char id[16];
    char name[32];
    int total_qty;
    int price;
    int promotion;
   struct Product *next;
   struct Batch *batch_head;
   struct Batch *batch_tail;
}Product;

typedef struct Store{
   struct Product *prod_head;
   //struct Batch *batch_head;
   //struct Batch *batch_tail;
}Store;


Store* init();
int import(char filename[] , int *batch_num , Store *store);
int price(char pid[] , int pri , Store* store);
int promo(char a[] , int n , char b[] , int p , Store* store);



#endif // COMMAND_DEF_H_INCLUDED
