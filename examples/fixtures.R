# Synthetic fixtures for smoke tests
people <- data.frame(id=sprintf("%06d",1:150000), group=factor(rep(c("甲","乙"),75000)), score=seq_len(150000)/100)
matrixB <- matrix(1:6, nrow=3, dimnames=list(NULL,c("A","B")))
save(people,matrixB,file="/tmp/peek-multi.RData")
