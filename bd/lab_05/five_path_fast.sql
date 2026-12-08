with first (node, num) as (select tgt, count(*) from e where src = 0 group by tgt),
second (node, num) as (select tgt, sum(first.num)  from first,  e where first.node  = e.src group by tgt),
third  (node, num) as (select tgt, sum(second.num) from second, e where second.node = e.src group by tgt),
fourth (node, num) as (select tgt, sum(third.num)  from third,  e where third.node  = e.src group by tgt),
fifth  (node, num) as (select tgt, sum(fourth.num) from fourth, e where fourth.node = e.src group by tgt)
select sum(num) from fifth;