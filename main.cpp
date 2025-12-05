#include <string>
#include <ctime>
#include <vector>
#include <iostream>
#include <typeinfo>
#include <thread>
#include <iomanip>
#include <sstream>
using namespace std;

struct item{ // folders and files share a lot of information, so they are both items
	string name;
	string t;
	vector<string> path; // vector of file names
	
	item(string name):name(name){ // constructor stores name path time
		time_t tim=time(0);
		struct tm tiim=*localtime(&tim);

		ostringstream os;
		os<<put_time(&tiim,"%d-%m-%Y %H-%M-%S");
		t=os.str();
	}
	
	void printPath(){
		for(int i=0;i<path.size();i++){
			cout<<path[i]<<"/";
		}
	}
	void printName(){
		cout<<name;
	}
	void printTime(){
		cout<<t<<endl;
	}
	virtual void printContents()=0;
	virtual void delSelf()=0;
	virtual ~item()=default;
};
struct file:item{ // files contain only text
	string contents="";
	
	file(string name, string contents):item(name+".txt"),contents(contents){} // just calls parent contructor
	void printContents(){
		cout<<contents<<"\n";
	}
	void delSelf(){ // delete self (for polymorphic simplicity)
		delete this;
	}
};
struct folder:item{ // folders contain items and nothing else
	vector<item*> contents;
	
	folder(string name):item(name){} // just calls parent contructor
	
	void printContents(){
		for(int i=0;i<contents.size();i++){
			contents[i]->printName();
			cout<<", ";
		}
		cout<<"\n";
	}
	item* goTo(string name){ // return the next named item, if exists
		for(int i=0;i<contents.size();i++){
			if(contents[i]->name!=name)continue;
			return contents[i];
		}
		return 0;
	}
	void add(item* n){
		if(contents.size()>=8){
			cout<<"directory full\n";
			delete n;
			return;
		}
		contents.push_back(n);
	}
	void delSelf(){ // delete self and subdirectories (this is the one where it actually happens recursively)
		for(int i=0;i<contents.size();i++){
			contents[i]->delSelf();
		}
		delete this;
	}
	void del(string name){ // delete specific contained item and subdirectories
		for(int i=0;i<contents.size();i++){
			if(contents[i]->name!=name)continue;
			contents[i]->delSelf();
			contents.erase(contents.begin()+i);
		}
	}
};



struct sys{
	vector<string> activePath={"root"};
	folder root{"root"};
	item* activeItem=&root;
	
	sys(){
		root.path=activePath;
	}
	
	void navigate(string name){
		if(typeid(*activeItem)==typeid(folder)){ // check if you can navigate further
			item* found=static_cast<folder*>(activeItem)->goTo(name);
			if(!found){
				cout<<"no such file or directory\n";
				return;
			}
			
			activePath.push_back(name);
			activeItem=found;
		}
	}
	void goTo(vector<string> path){ // navigate but from the start
		activeItem=&root;
		activePath={"root"};
		for(int i=1;i<path.size();i++){
			navigate(path[i]);
		}
	}
	void goBack(){ // use goTo to go back a layer
		if(activePath.size()<2)return;
		activePath.pop_back();
		goTo(activePath);
	}
	void add(item* n){ // add item to current directory, if possible
		n->path=activePath;
		n->path.push_back(n->name);
		if(typeid(*activeItem)==typeid(folder)){ // check if activeItem is folder
			static_cast<folder*>(activeItem)->add(n);
		}
	}
	void del(){ // deletes active item and potential subdirectories
		if(activePath.size()<2)return;
		string delet=activeItem->name;
		goBack(); // so we can remove reference from parent folder
		static_cast<folder*>(activeItem)->del(delet);
	}
	void updateName(string nam){
		activeItem->name=nam;
		if(typeid(*activeItem)==typeid(file)){ // check if activeItem is file
			activeItem->name+=".txt";
		}
		activeItem->path.pop_back();
		activeItem->path.push_back(activeItem->name);
		activePath.pop_back();
		activePath.push_back(activeItem->name);
	}
	void updateContents(string cont){
		if(typeid(*activeItem)==typeid(file)){ // check if activeItem is file
			static_cast<file*>(activeItem)->contents=cont;
		}
	}
	void printPath(){activeItem->printPath();}
	void printTime(){activeItem->printTime();}
	void printContents(){activeItem->printContents();}
};



int main(){
	bool valid=0,kill=0;
	string input;
	sys s; // the file system
	s.printPath();
	while(run){
		cin>>input;
		// each check and potential execution based on the input is its own thread
		// trust me this is optimal
		// lambda functions are cool
		// they all get access to input and valid and some get s if they need it
		thread a([input,&valid]{
		if(input=="help"){
			cout<<"help: helps you, you are welcome\ntime: displays time\nleaf: leafs the program\ngoto: goto item in current directory with argument name\nfile: adds new file with argument name, contents(no spaces)\nback: go up one layer\nshow: shows current item's contents\nfold: created new folder with argument name\nnuke: deletes current item and subdirectories\ncont: edit content of file\nname: change name of item\n";
			valid=1;
		}});
		thread b([input,&valid,&s]{
		if(input=="time"){
			s.printTime();
			valid=1;
		}});
		thread c([input,&valid,&kill]{
		if(input=="leaf"||input=="0"){ // make like a tree and get out of here
			kill=1;
			valid=1;
		}});
		thread d([input,&valid,&s]{
		if(input=="goto"){
			string temp;
			cin>>temp;
			s.navigate(temp);
			valid=1;
		}});
		thread e([input,&valid,&s]{
		if(input=="file"){
			string temp,temp2;
			cin>>temp2>>temp;
			s.add(new file(temp2,temp));
			valid=1;
		}});
		thread f([input,&valid,&s]{
		if(input=="back"){
			s.goBack();
			valid=1;
		}});
		thread g([input,&valid,&s]{
		if(input=="show"){
			s.printContents();
			valid=1;
		}});
		thread h([input,&valid,&s]{
		if(input=="fold"){
			string temp;
			cin>>temp;
			s.add(new folder(temp));
			valid=1;
		}});
		thread i([input,&valid,&s]{
		if(input=="nuke"){
			s.del();
			valid=1;
		}});
		thread j([input,&valid,&s]{
		if(input=="name"){
			string temp;
			cin>>temp;
			s.updateName(temp);
			valid=1;
		}});
		thread k([input,&valid,&s]{
		if(input=="cont"){
			string temp;
			cin>>temp;
			s.updateContents(temp);
			valid=1;
		}});
		// we have to wait to make sure everything has been taken care of before the next loop to make sure everything is up to date by the time we display or change anything, but checking everything at once still seems to have sped things up a bit
		a.join();
		b.join();
		c.join();
		d.join();
		e.join();
		f.join();
		g.join();
		h.join();
		i.join();
		j.join();
		k.join();
		if(!valid)cout<<"invalid command\n";
		if(kill)return 0;
		valid=0; // reset for next loop
		s.printPath();
	}
	cout<<"\n\ndone!\n";
	return 0;
}