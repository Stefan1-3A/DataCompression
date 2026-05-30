#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <thread>
#include <chrono>
#include <cctype>

using namespace std;

string compressRLE(const string& data) {
    if (data.empty()) {
        return "";
    }

    string compressed;
    int count = 1;

    for (int i = 1; i < data.length(); i++) {
        if (data[i] == data[i - 1]) {
            count++;
        }
        else {
            compressed += to_string(count);
            compressed += data[i - 1];
            count = 1;
        }
    }

    compressed += to_string(count);
    compressed += data[data.length() - 1];

    return compressed;
}

void addRun(vector<pair<char, int>>& runs, char character, int count) {
    if (!runs.empty() && runs.back().first == character) {
        runs.back().second += count;
    }
    else {
        runs.push_back({ character, count });
    }
}

vector<pair<char, int>> parseRLE(const string& compressed) {
    vector<pair<char, int>> runs;
    int count = 0;

    for (char c : compressed) {
        if (isdigit(c)) {
            count = count * 10 + (c - '0');
        }
        else {
            addRun(runs, c, count);
            count = 0;
        }
    }

    return runs;
}

string buildRLE(const vector<pair<char, int>>& runs) {
    string result;

    for (auto run : runs) {
        result += to_string(run.second);
        result += run.first;
    }

    return result;
}

string mergeRLEParts(const vector<string>& parts) {
    vector<pair<char, int>> mergedRuns;

    for (const string& part : parts) {
        vector<pair<char, int>> runs = parseRLE(part);

        for (auto run : runs) {
            addRun(mergedRuns, run.first, run.second);
        }
    }

    return buildRLE(mergedRuns);
}

void compressChunk(
    const string& data,
    int start,
    int end,
    string& result
) {
    string chunk = data.substr(start, end - start);
    result = compressRLE(chunk);
}

int main() {
    string fileName;

    cout << "Choose input file (small / medium / large): ";
    cin >> fileName;

    string inputPath = "data/" + fileName + ".txt";

    ifstream inputFile(inputPath);

    if (!inputFile) {
        cout << "Error: Could not open " << inputPath << endl;
        return 1;
    }

    string data;
    getline(inputFile, data);
    inputFile.close();

    int numberOfThreads = 4;

    vector<thread> threads;
    vector<string> partialResults(numberOfThreads);

    int dataSize = data.length();
    int chunkSize = dataSize / numberOfThreads;

    auto startTime = chrono::high_resolution_clock::now();

    for (int i = 0; i < numberOfThreads; i++) {
        int start = i * chunkSize;
        int end;

        if (i == numberOfThreads - 1) {
            end = dataSize;
        }
        else {
            end = start + chunkSize;
        }

        threads.push_back(
            thread(
                compressChunk,
                cref(data),
                start,
                end,
                ref(partialResults[i])
            )
        );
    }

    for (int i = 0; i < numberOfThreads; i++) {
        threads[i].join();
    }

    string compressed = mergeRLEParts(partialResults);

    auto endTime = chrono::high_resolution_clock::now();

    ofstream outputFile("results/threads_output.txt");

    if (!outputFile) {
        cout << "Error: Could not create output file.\n";
        return 1;
    }

    outputFile << compressed;
    outputFile.close();

    chrono::duration<double> duration = endTime - startTime;

    int originalSize = data.length();
    int compressedSize = compressed.length();

    double compressionRatio =
        (double)compressedSize / originalSize * 100.0;

    cout << "===== Threaded RLE Compression =====\n";
    cout << "Input file: " << inputPath << endl;
    cout << "Number of threads: " << numberOfThreads << endl;

    if (data.length() <= 100) {
        cout << "Original data: " << data << endl;
    }
    else {
        cout << "Original data: [Too large to display]\n";
    }

    if (compressed.length() <= 100) {
        cout << "Compressed data: " << compressed << endl;
    }
    else {
        cout << "Compressed data: [Too large to display]\n";
    }

    cout << endl;

    cout << "Original size: "
        << originalSize
        << " characters\n";

    cout << "Compressed size: "
        << compressedSize
        << " characters\n";

    cout << "Compression ratio: "
        << compressionRatio
        << "%\n";

    cout << "Execution time: "
        << duration.count()
        << " seconds\n";

    cout << "\nCompressed output saved to results/threads_output.txt\n";

    return 0;
}
