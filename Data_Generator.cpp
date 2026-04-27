#include <iostream>
#include <random>
#include <thread>
#include <vector>
#include <cstdint>
#include <cstdlib>
#include <chrono>
#include<queue>
#include<mutex>
using namespace std;
class SPSCQueue {
	vector<int> buffer;
	int capacity;
	atomic<size_t> head{ 0 };
	atomic<size_t> tail{ 0 };
public:
	SPSCQueue(int cap) : capacity(cap), buffer(cap) {}
	bool push(int val) {
		size_t currentTail = tail.load(memory_order_relaxed);
		size_t nextTail = (currentTail + 1) % capacity;
		if (nextTail == head.load(memory_order_acquire)) {
			return false; // Queue is full
		}
		buffer[currentTail] = val;
		tail.store(nextTail, memory_order_release);
		return true;
	}
	bool pop(int &val) {
		size_t currentHead = head.load(memory_order_relaxed);
		if (currentHead == tail.load(memory_order_acquire)) {
			return false; // Queue is empty
		}
		val = buffer[currentHead];
		head.store((currentHead + 1) % capacity, memory_order_release);
		return true;
	}
};
chrono::steady_clock::time_point lastOutputTime;
atomic<bool> dataGeneratorDone{ false };
bool firstFilterOutput = true;
deque<int> filterQueue;
vector<long long> latencyMeasurements;
vector<double> filterCoeff = { 0.00025177 ,0.008666992,0.078025818,0.24130249,0.343757629,0.24130249,0.078025818,0.008666992,0.000125885};

//Function to generate random numbers between 0 and 255
vector<int> generateDataRand(){
	uint8_t n1 = rand() % 256;
	uint8_t n2 = rand() % 256;
	return { n1,n2 };
}

//Function to ocntinuously generate data and push it to the queue, while ensuring that the queue size does not exceed m
void dataGenerator(int m,int T,SPSCQueue& dataQueue	) {
	int i = 0;
	while (i < 2000) {
		vector<int> v = generateDataRand();
		while (!dataQueue.push(v[0]));
		while (!dataQueue.push(v[1]));
		i++;
	}
	dataGeneratorDone = true;
}

//Function to filter the data using the given coefficients, while ensuring that the filter queue size does not exceed 9
void filter(int T, SPSCQueue& dataQueue) {
	while (true) {
		int raw;
		if(!dataQueue.pop(raw)) {
			if (dataGeneratorDone) {
				break;
			}
			continue;
		}
		filterQueue.push_back(raw);
		if (filterQueue.size() < 9) {
			continue;
		}
		if (filterQueue.size() > 9) {
			filterQueue.pop_front();
		}
		double filteredValue = 0;
		for (int k = 0;k < 9;k++) {
			filteredValue += filterQueue[k] * filterCoeff[k];
		}
		if (firstFilterOutput) {
			lastOutputTime = chrono::steady_clock::now();
			firstFilterOutput = false;
		}
		else {
			auto currentTime = chrono::steady_clock::now();
			auto latency = chrono::duration_cast<chrono::nanoseconds>(currentTime - lastOutputTime).count();
			latencyMeasurements.push_back(latency);
			lastOutputTime = currentTime;
		}
	}
	for (int i = 0;i<latencyMeasurements.size();i++) {
		cout <<"Iteration: "<<i+1<< " Latency: " << latencyMeasurements[i] << " nanoseconds" << endl;
	}
}


int main()
{
	int m,TV,T;
	cout << "Enter number of columns per row" << endl;
	cin >> m;
	cout << "Enter Threshold Value" << endl;
	cin >> TV;
	cout << "Enter Time Interval in Nanoseconds" << endl;
	cin >> T;
	SPSCQueue dataQueue(m);
	thread data(dataGenerator,m,T,ref(dataQueue));
	thread filterThread(filter,T,ref(dataQueue)	);
	data.join(); filterThread.join();
}

