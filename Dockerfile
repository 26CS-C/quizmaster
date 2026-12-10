# Dockerfile: tells the hosting site how to build and run QuizMaster
FROM debian:bookworm-slim

RUN apt-get update && apt-get install -y g++ && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY quizmaster.h server.cpp questions.cpp files.cpp rewards.cpp engine.cpp utils.cpp ./
RUN g++ -O2 -std=c++11 server.cpp questions.cpp files.cpp rewards.cpp engine.cpp utils.cpp -o quizserver

COPY questions.txt index.html ./
EXPOSE 8080
CMD ["./quizserver"]
