#include<bits/stdc++.h>
using namespace std;

#define ff_no 12288
#define NFFMIN 1000
int n,m;
int NFF;
typedef struct process{
    int size;
    vector<int> indices;
    int cnt;
    uint16_t page_table[2048];
    uint16_t history[2048];

}process;

typedef struct frame_element{
    int frame_no;
    int last_pid;
    int last_page;

}frame_element;

struct stats {
    int page_accesses;
    int page_faults;
    int page_replacements;
    int attempts[4];  
};


vector<process> processes;
queue<int> ready_queue;
deque<frame_element> FFLIST;
vector<stats> process_stats;
stats total_stats;





void initialize_kernel_data(){
while (!ready_queue.empty()) ready_queue.pop();
FFLIST.clear();
for(int i=0;i<n;i++){
    ready_queue.push(i);
}
for(int i=0;i<ff_no;i++){
    frame_element temp;
    temp.frame_no=i;
    temp.last_page=-1;
    temp.last_pid=-1;
    FFLIST.push_back(temp);
}
// reverse(FFLIST.begin(),FFLIST.end());
process_stats.resize(n);
for(int i=0;i<n;i++) {
    process_stats[i].page_accesses=0;
    process_stats[i].page_faults=0;
    process_stats[i].page_replacements= 0;
    for(int j=0;j<4;j++) {
        process_stats[i].attempts[j] = 0;
    }
}

total_stats.page_accesses = 0;
total_stats.page_faults = 0;
total_stats.page_replacements = 0;
for(int j=0;j<4;j++) {
    total_stats.attempts[j] = 0;
}
NFF=12288;


}

int find_victim_page(int process_no){
    int ans=10;
    int min=0xFFFF;
    process p=processes[process_no];

    for(int i=10;i<2048;i++){
        if((p.page_table[i] & (1 << 15)) && p.history[i] < min) {
            ans = i;
            min = p.history[i];
        }
    }
return ans;

}



void process_request(){

    for(auto &v:processes){

        for(int i=0;i<10;i++){
            frame_element fr;
          if(!FFLIST.empty()) { 
            fr=FFLIST[0];
           FFLIST.pop_front();
           NFF--;
           v.page_table[i]=(1 << 15) | fr.frame_no;
           v.history[i]=0xFFFF;
          }
        }

    }


    int active_process=n;
    while(active_process>0){
    
      int process_no=ready_queue.front();
      ready_queue.pop();
    
      process &p=processes[process_no];

      int k=p.indices[p.cnt];
      #ifdef VERBOSE
      cout <<"+++ Process " << process_no << " : Search " << p.cnt+1<< '\n';
      #endif
    int l=0;
    int r=p.size-1;
    int mid;
     while(l<r){
         mid=(l+r)/2;
         process_stats[process_no].page_accesses++;
         total_stats.page_accesses++;

         int page_index = 10+(mid/1024);

         if(!(p.page_table[page_index]&(1<<15))){
            process_stats[process_no].page_faults++;
            total_stats.page_faults++;


            if(NFF>NFFMIN){
                frame_element fr;
                fr=FFLIST[0];
                FFLIST.pop_front();
                #ifdef VERBOSE
                cout << "   Fault on page " << page_index << " : Free frame " << fr.frame_no <<" found\n";
                #endif
                NFF--;
                processes[process_no].page_table[page_index]=(1 << 15) | fr.frame_no;
                processes[process_no].history[page_index]=0xFFFF;
                

            }
            else if(NFF==NFFMIN){
                process_stats[process_no].page_replacements++;
                total_stats.page_replacements++;
                
                int victim_pageno=find_victim_page(process_no);
                int new_fr_no=-1;
                bool found = false;
                int attempt_used = 0;
                int victim_frno=processes[process_no].page_table[victim_pageno]& ~(1 << 15);
                #ifdef VERBOSE
                cout << "   Fault on page " << page_index << " To Replace Page " << victim_pageno <<" at Frame "<<victim_frno<<" [history= "<<processes[process_no].history[victim_pageno]<<" ]\n";
                #endif




                if(new_fr_no==-1){
                    

                    for (auto it = FFLIST.begin(); it != FFLIST.end() && !found; ) {
                        if (it->last_pid == process_no && it->last_page == page_index) {
                            new_fr_no=it->frame_no;
                            found = true;
                            attempt_used = 0;
                            it = FFLIST.erase(it);  
                        } else {
                            ++it;
                        }
                    }
                    if(found){
                        #ifdef VERBOSE
                        cout << "       Attempt 1: Page found in free frame " << new_fr_no << '\n';
                        #endif

                    }



                }
                 if(!found){
                    

                    for (auto it = FFLIST.begin(); it != FFLIST.end() && !found; ) {
                        if (it->last_pid == -1 && it->last_page == -1) {
                            new_fr_no=it->frame_no;
                            found = true;
                            attempt_used = 1;
                            it = FFLIST.erase(it);  
                        } else {
                            ++it;
                        }
                    }
                    if(found){
                        #ifdef VERBOSE
                        cout << "       Attempt 2: Free frame " << new_fr_no << " owned by no process found\n ";
                        #endif

                    }


                }
                 if(!found){
                    int r1;

                    for (auto it = FFLIST.begin(); it != FFLIST.end() && !found; ) {
                        if (it->last_pid == process_no) {
                            new_fr_no=it->frame_no;
                            r1=it->last_page;
                            found = true;
                            attempt_used = 2;
                            it = FFLIST.erase(it);  
                        } else {
                            ++it;
                        }
                    }
                    if(found){
                        #ifdef VERBOSE
                        cout << "       Attempt 3: Own page " << r1 << " found in free frame "<<new_fr_no<<'\n';
                        #endif

                    }


                }
                 if(!found){
    

                    auto it=FFLIST.begin();
                    new_fr_no=it->frame_no;
                    it = FFLIST.erase(it);
                    found = true;
                    attempt_used = 3;
                    if(found){
                        #ifdef VERBOSE
                        cout << "       Attempt 4: Free frame " << new_fr_no << " owned by Process "<<it->last_pid<<" chosen\n";
                        #endif

                    }

                }

                process_stats[process_no].attempts[attempt_used]++;
                total_stats.attempts[attempt_used]++;

                frame_element temp1;
                processes[process_no].page_table[page_index]=(1<<15)|new_fr_no;
                processes[process_no].history[page_index] = 0xFFFF;

                temp1.frame_no=processes[process_no].page_table[victim_pageno]& ~(1 << 15);
                processes[process_no].page_table[victim_pageno]=0;
                processes[process_no].history[victim_pageno]=0;
                temp1.last_pid=process_no;
                temp1.last_page=victim_pageno;

                FFLIST.push_front(temp1);
  
                

            }

        }
        processes[process_no].page_table[page_index]|=(1<<14);
         if(k<=mid) r=mid;
         else l=mid+1;

        

      }

      processes[process_no].cnt++;
      for(int i=0;i<2048;i++){
        if((processes[process_no].page_table[i]&(1<<15))){
            processes[process_no].history[i] = (processes[process_no].history[i] >> 1) |(((processes[process_no].page_table[i] >> 14) & 1) << 15);
            processes[process_no].page_table[i] &= ~(1<<14);
        
        }
        
      }


      if((processes[process_no].cnt)==m){

            for(int i=0;i<2048;i++){
                if((processes[process_no].page_table[i]&(1<<15))){
                    int fr_no=processes[process_no].page_table[i]& ~(1 << 15);
                    processes[process_no].page_table[i]=0;
                    processes[process_no].history[i]=0;
                    frame_element fr;
                    fr.frame_no=fr_no;
                    fr.last_page=-1;
                    fr.last_pid=-1;
                    FFLIST.push_front(fr);
                    NFF++;


                    

                }
            }
       active_process--;

      }
      else{
        ready_queue.push(process_no);
      }




    }



   

}


void print_statistics() {
    cout << "+++ Page access summary\n";
    cout << "PID    Accesses    Faults             Replacements        Attempts\n";
    
    for(int i=0;i<n;i++) {
        double fault_percent = (double)process_stats[i].page_faults / process_stats[i].page_accesses*100;
        double replacement_percent = (double)process_stats[i].page_replacements / process_stats[i].page_accesses*100;
        
        cout<<i<<"      "<<process_stats[i].page_accesses<<"        "<<process_stats[i].page_faults<<" ("<<fixed<<setprecision(2)<<fault_percent<<"%)       "<<process_stats[i].page_replacements<<" ("<<fixed<<setprecision(2)<<replacement_percent<<"%)       ";
        double attempt_percents[4];
        for(int j = 0; j < 4; j++) {
            if(process_stats[i].page_replacements > 0) {
                attempt_percents[j] = (double)process_stats[i].attempts[j] / process_stats[i].page_replacements*100;
            } else {
                attempt_percents[j] = 0;
            }
        }
        cout <<process_stats[i].attempts[0]<< " + "<<process_stats[i].attempts[1]<< " + "<<process_stats[i].attempts[2]<< " + "<<process_stats[i].attempts[3]<< " ("<<fixed << setprecision(2)<<attempt_percents[0]<<"% + "<<attempt_percents[1]<<"% + "<<attempt_percents[2]<<"% + "<<attempt_percents[3]<<"%)\n";
    }
    
    double total_fault_percent = (double)total_stats.page_faults / total_stats.page_accesses * 100;
    double total_replacement_percent = (double)total_stats.page_replacements / total_stats.page_accesses * 100;
    
    cout<<"Total    "<<total_stats.page_accesses<<"        "<<total_stats.page_faults<<"("<<fixed<<setprecision(2)<<total_fault_percent<<"%)       "<<total_stats.page_replacements<< " ("<<fixed<<setprecision(2)<<total_replacement_percent<<"%)     ";
    
    double total_attempt_percents[4];
    for(int j = 0; j < 4; j++) {
        if(total_stats.page_replacements > 0) {
            total_attempt_percents[j] = (double)total_stats.attempts[j] / total_stats.page_replacements * 100;
        } else {
            total_attempt_percents[j] = 0;
        }
    }
    
    cout<<total_stats.attempts[0]<<" + "<<total_stats.attempts[1]<<" + "<<total_stats.attempts[2]<<" + "<<total_stats.attempts[3]<<" ("<<fixed<<setprecision(2)<<total_attempt_percents[0]<<"% + "<<total_attempt_percents[1]<<"% + "<<total_attempt_percents[2]<<"% + "<<total_attempt_percents[3]<< "%)\n";
}



int main(){

    FILE *fp=fopen("search.txt","r");
    fscanf(fp,"%d",&n);
    //n=2;
    fscanf(fp,"%d",&m);
    processes.clear();
  for(int i=0;i<n;i++){
    process temp;
    temp.indices.resize(m);
    temp.cnt=0;
    fscanf(fp,"%d",&temp.size);
    for(int j=0;j<m;j++){
        fscanf(fp,"%d",&temp.indices[j]);
    }
    memset(temp.page_table, 0, sizeof(temp.page_table));
    memset(temp.history, 0, sizeof(temp.history));
    processes.push_back(temp);
  }
  fclose(fp);

  cout<<"+++Simulation data read from file\n";
  initialize_kernel_data();
  cout<<"+++ Kernel data initialized\n";
  process_request();
  print_statistics();


return 0;

}














