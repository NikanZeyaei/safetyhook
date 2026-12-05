#include <boost/ut.hpp>
#include <safetyhook.hpp>

using namespace boost::ut;

static suite<"allocator"> allocator_tests = [] {
    "Allocator reuses freed memory"_test = [] {
        const auto allocator = safetyhook::Allocator::create();
        auto first_allocation = allocator->allocate(128);

        expect(first_allocation.has_value());

        const auto first_allocation_address = first_allocation->address();
        const auto second_allocation = allocator->allocate(256);

        expect(second_allocation.has_value());
        expect(neq(second_allocation->address(), first_allocation_address));

        first_allocation->free();

        const auto third_allocation = allocator->allocate(64);

        expect(third_allocation.has_value());
        expect(eq(third_allocation->address(), first_allocation_address));

        const auto fourth_allocation = allocator->allocate(64);

        expect(fourth_allocation.has_value());
        expect(eq(fourth_allocation->address(), third_allocation->address() + 64));
    };

    "Destroying the allocator releases its memory"_test = [] {
        uint8_t* address = nullptr;

        {
            const auto allocator = safetyhook::Allocator::create();
            auto allocation = allocator->allocate(128);

            expect(fatal(allocation.has_value()));

            address = allocation->data();
        }

        // The block was unmapped: the query either reports a free region or no mapping at all.
        const auto info = safetyhook::vm_query(address);

        expect(!info.has_value() || info->is_free);
    };
};
