	#include "Hooks.hpp"

	#include <xbyak/xbyak.h>

	namespace Hooks
	{
		namespace
		{
			RE::TESCameraState* g_lastValidCameraState;
		}

		void Install()
		{
			REL::Relocation<std::uintptr_t> target{ REL::Offset(0x124BB89) };

			struct Patch : Xbyak::CodeGenerator
			{
				Patch(std::uintptr_t ret)
				{
					Xbyak::Label save;
					Xbyak::Label fallback;
					Xbyak::Label done;

					// if (rax != PlayerCameraTransition) goto save;
					cmp(rax, ptr[rbx + 0x108]);
					jne(save);

					// rax == PlayerCameraTransition
					mov(rdi, reinterpret_cast<std::uintptr_t>(&g_lastValidCameraState));
					mov(rdi, ptr[rdi]);
					test(rdi, rdi);
					jz(fallback);

					// use last valid state
					mov(rax, rdi);
					mov(rdi, reinterpret_cast<std::uintptr_t>(&g_lastValidCameraState));
					mov(qword[rdi], 0);
					jmp(done);

					L(fallback);
					// fallback to ThirdPerson
					mov(rax, ptr[rbx + 0x120]);
					jmp(done);

					L(save);
					// g_lastValidCameraState = rax;
					mov(rdi, reinterpret_cast<std::uintptr_t>(&g_lastValidCameraState));
					mov(ptr[rdi], rax);

					L(done);
					// original instruction
					mov(ptr[rsp + 0x40], rax);

					jmp(ptr[rip]);
					dq(ret);
				}
			};

			Patch p(target.address() + 0x5);

			auto& trampoline = F4SE::GetTrampoline();
			void* buf = trampoline.allocate(p);
			trampoline.write_branch<5>(target.address(), buf);
		}
	}
