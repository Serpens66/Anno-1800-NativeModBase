namespace replacement_test {
int concurrentOwners(unsigned char* image,bool steam) {
    using namespace nmb::region::replacements;
    nmb::region::RegionTable names{};
    names.count=1;
    names.rows[0].ordinal=8;
    auto ticket=std::make_shared<nmb::region::RewardCatalog>(image,steam,names);
    auto current=[&]{return &ticket->regions();};
    Owners directory;
    Original parent{},row{};
    row[1]=parent[1]=101;
    Expanded extra{};
    extra[1]=101;
    unsigned char reader[0x92]{};
    reader[0x91]=1;
    Configuration::Identity id{ticket,&row};
    Owners::Sample observation{id,&parent,reader};
    auto sample=[&]{return observation;};
    auto start=[&](unsigned target){
        extra[8]=target;
        auto write=directory.begin(id);
        XmlColumns xml{
            [](void*,const char*,uint32_t)->unsigned char{return 0;},
            [](void*,const char*,uint32_t*)->unsigned char{return 0;}};
        RowCapture capture(id.owner,current(),{parent,extra,{},{}},xml);
        if (!write || !capture.append(current,reader,{&row,1},&row,&parent) ||
            !write->draft.finish(id,capture,current,{&row,1})) return Owners::Write{};
        return write;
    };
    auto first=start(900);
    auto original=start(901);
    VERIFY(first && original && !directory.complete(first,{&row,1}));
    VERIFY(directory.complete(original,{&row,1}) && !directory.complete(original,{&row,1}));
    auto publish=[&]{return directory.publish(sample,[]{});};
    auto value=[&]{return directory.select(sample,101,8);};
    VERIFY(publish() && value()==901u);
    auto retained=directory.find(id);
    VERIFY(retained);

    Original child=row;
    Configuration::Identity childId{ticket,&child};
    auto pendingChild=directory.begin(childId);
    VERIFY(pendingChild && pendingChild->draft.copied(childId,{&child,1},*retained,&row,{&row,1}));

    // Block a lookup after pinning the first generation, replace only
    // the extra column and republish the same native cells and ticket.
    std::latch entered(1),resume(1);
    std::optional<uint32_t> result;
    bool resolved=false;
    std::thread worker([&]{
        result=directory.selectSession(sample,101,[&]{
            resolved=true;
            entered.count_down();
            resume.wait();
            return uint16_t{8};
        });
        if (!resolved) entered.count_down();
    });
    entered.wait();
    auto next=start(902);
    bool replaced=next && !value() && !retained->select([&]{return id;},101,8) &&
        directory.complete(next,{&row,1}) && !value() && publish();
    resume.count_down();
    worker.join();
    VERIFY(resolved && replaced && !result && value()==902u);
    VERIFY(!directory.complete(pendingChild,{&child,1},retained) && !directory.find(childId));
    auto newer=directory.find(id);
    auto retry=directory.begin(childId);
    VERIFY(newer && retry && retry->draft.copied(childId,{&child,1},*newer,&row,{&row,1}));
    VERIFY(directory.complete(retry,{&child,1},newer));
    auto inherited=directory.find(childId);
    VERIFY(inherited && inherited->select([&]{return childId;},101,8)==902u);
    directory.erase(&child);

    // Force both return orders. The last callback to return must not
    // revive a publication that started while another one was running.
    for (bool outerFirst:{false,true}) {
        std::latch started(1),nested(1),release(1),inside(1);
        bool a{},b{},enteredOuter{},enteredInner{};
        std::thread outer([&]{
            a=directory.publish(sample,[&]{enteredOuter=true;started.count_down();nested.wait();});
            if (!enteredOuter) started.count_down();
        });
        started.wait();
        std::thread inner([&]{
            b=directory.publish(sample,[&]{enteredInner=true;inside.count_down();release.wait();});
            if (!enteredInner) inside.count_down();
        });
        // Wait for entry explicitly, without relying on thread scheduling.
        inside.wait();
        if (outerFirst) {
            nested.count_down();
            outer.join();
            release.count_down();
            inner.join();
        } else {
            release.count_down();
            inner.join();
            nested.count_down();
            outer.join();
        }
        VERIFY(enteredOuter && enteredInner && !a && !b && !value() && publish() && value()==902u);
    }
    directory.erase(id.owner);
    VERIFY(!directory.find(id) && !value() && !publish());
    std::puts("GlobalConfig ownership verified across concurrent readers and publishers.");
    return 0;
}
}
