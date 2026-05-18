FROM gcc:14

WORKDIR /app
COPY main.c Makefile ./
RUN make

CMD ["./equation_solver"]
